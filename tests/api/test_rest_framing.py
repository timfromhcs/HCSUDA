"""Verify HTTP framing on the real server through its loopback socket."""

import base64
import json
import os
import shutil
import socket
import subprocess
import sys
import tempfile
import time
from contextlib import contextmanager
from pathlib import Path


HOST = "127.0.0.1"
TOKEN = "ab" * 32


def request(port, method, target, headers, body=b"", *, fragmented=False, timeout=5):
    head = f"{method} {target} HTTP/1.1\r\n{headers}\r\n".encode("ascii")
    with socket.create_connection((HOST, port), timeout=timeout) as conn:
        if fragmented:
            conn.sendall(head)
            conn.settimeout(0.15)
            try:
                premature = conn.recv(1, socket.MSG_PEEK)
            except TimeoutError:
                premature = b""
            assert not premature, "server replied before receiving the declared body"
            conn.settimeout(5)
            conn.sendall(body)
        else:
            conn.sendall(head + body)
        response = bytearray()
        while chunk := conn.recv(4096):
            response.extend(chunk)
    return bytes(response)


@contextmanager
def running_server(*flags, env_overrides=None):
    with socket.socket() as reserve:
        reserve.bind((HOST, 0))
        port = reserve.getsockname()[1]
    sandbox = tempfile.mkdtemp(prefix="hcsuda-rest-test-")
    env = os.environ.copy()
    env.update(env_overrides or {})
    env["LOCALAPPDATA"] = sandbox
    env["APPDATA"] = sandbox
    with subprocess.Popen(
        [sys.argv[1], "--port", str(port), "--token", TOKEN, *flags],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
        env=env,
        creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
    ) as server:
        try:
            local = f"Host: {HOST}:{port}\r\n"
            for attempt in range(40):
                try:
                    request(port, "GET", "/api/v1/health", local)
                    break
                except ConnectionRefusedError:
                    time.sleep(0.05)
            else:
                raise RuntimeError("loopback server did not start")

            yield port, local
        finally:
            server.terminate()
            server.wait(timeout=5)
            shutil.rmtree(sandbox, ignore_errors=True)


def main():
    with running_server() as (port, local):
        body = b"__global__ void probe() {}"
        auth = local + f"Authorization: Bearer {TOKEN}\r\n"
        reply = request(
            port, "POST", "/api/v1/translation/scan",
            auth + f"content-length: {len(body)}\r\n", body, fragmented=True,
        )
        assert reply.startswith(b"HTTP/1.1 200 "), reply
        assert json.loads(reply.split(b"\r\n\r\n", 1)[1])["bytes"] == len(body)
        assert request(
            port, "GET", "/api/v1/health", "Host: example.invalid\r\n"
        ).startswith(b"HTTP/1.1 403 ")
        assert request(
            port, "GET", "/api/v1/health", local + "Content-Length: 0\r\nCONTENT-LENGTH: 0\r\n"
        ).startswith(b"HTTP/1.1 400 ")
        assert request(
            port, "GET", "/api/v1/health", local + "Content-Length: 65537\r\n"
        ).startswith(b"HTTP/1.1 413 ")
        assert request(port, "POST", "/mcp", auth).startswith(b"HTTP/1.1 404 ")
    print("REST_HTTP_FRAMING_PASS")


def mcp_http():
    with running_server("--experimental-mcp-http") as (port, local):
        auth = local + f"Authorization: Bearer {TOKEN}\r\n"

        def post(method="server/discover", version="2026-07-28", routing=None,
                 header_name=None, extra="", authenticated=True, **params):
            params["_meta"] = {
                "io.modelcontextprotocol/protocolVersion": version,
                "io.modelcontextprotocol/clientCapabilities": {},
            }
            body = json.dumps({
                "jsonrpc": "2.0", "id": 8, "method": method, "params": params
            }).encode("utf-8")
            headers = (
                (auth if authenticated else local)
                + f"Content-Type: application/json\r\nContent-Length: {len(body)}\r\n"
                + f"MCP-Protocol-Version: {version}\r\nMcp-Method: {routing or method}\r\n"
                + (f"Mcp-Name: {header_name}\r\n" if header_name is not None else "")
                + extra
            )
            reply = request(port, "POST", "/mcp", headers, body)
            status = int(reply.split(b" ", 2)[1])
            return status, json.loads(reply.split(b"\r\n\r\n", 1)[1])

        status, reply = post()
        assert status == 200 and reply["result"]["supportedVersions"] == ["2026-07-28"]
        assert post(authenticated=False)[0] == 401
        assert post(extra="Origin: http://example.invalid\r\n")[0] == 403
        assert post(extra="MCP-METHOD: server/discover\r\n")[0] == 400
        status, reply = post(routing="tools/list")
        assert status == 400 and reply["error"]["code"] == -32020
        status, reply = post(version="1900-01-01")
        assert status == 400 and reply["error"]["data"]["supported"] == ["2026-07-28"]
        encoded_name = base64.b64encode(b"hcsuda_status").decode("ascii")
        status, reply = post("tools/call", header_name=f"=?base64?{encoded_name}?=",
                             name="hcsuda_status")
        assert status == 200 and reply["result"]["isError"] is False
        status, reply = post("tools/call", header_name="different", name="hcsuda_status")
        assert status == 400 and reply["error"]["code"] == -32020
        reply = request(port, "GET", "/mcp", auth)
        assert reply.startswith(b"HTTP/1.1 405 ") and b"Allow: POST\r\n" in reply
    print("MCP_HTTP_LOOPBACK_PASS")


def mcp_http_local_client():
    """Exercise the documented local HTTP MCP header protocol without an SDK."""
    with running_server("--experimental-mcp-http") as (port, local):
        auth = local + f"Authorization: Bearer {TOKEN}\r\n"

        def post(method, routing=None, header_name=None, version="2026-07-28", **params):
            params["_meta"] = {
                "io.modelcontextprotocol/protocolVersion": version,
                "io.modelcontextprotocol/clientCapabilities": {},
            }
            body = json.dumps({
                "jsonrpc": "2.0", "id": 9, "method": method, "params": params
            }).encode("utf-8")
            headers = (
                auth
                + f"Content-Type: application/json\r\nContent-Length: {len(body)}\r\n"
                + f"MCP-Protocol-Version: {version}\r\nMcp-Method: {routing or method}\r\n"
                + (f"Mcp-Name: {header_name}\r\n" if header_name else "")
            )
            reply = request(port, "POST", "/mcp", headers, body)
            status = int(reply.split(b" ", 2)[1])
            return status, json.loads(reply.split(b"\r\n\r\n", 1)[1])

        status, discovered = post("server/discover")
        assert status == 200 and "2026-07-28" in discovered["result"]["supportedVersions"]
        status, listed = post("tools/list")
        assert status == 200 and listed["result"]["tools"]
        tool_names = {tool["name"] for tool in listed["result"]["tools"]}
        assert "hcsuda_status" in tool_names
        encoded_name = base64.b64encode(b"hcsuda_status").decode("ascii")
        status, called = post("tools/call", header_name=f"=?base64?{encoded_name}?=",
                              name="hcsuda_status")
        assert status == 200 and called["result"]["isError"] is False
        assert json.loads(called["result"]["content"][0]["text"])["product"] == "HCSUDA"
    print("MCP_HTTP_LOCAL_CLIENT_PASS")


def mcp_http_sdk():
    import anyio
    import httpx2
    from importlib.metadata import version

    sdk_version = version("mcp")
    if sdk_version.startswith("1."):
        from mcp import ClientSession
        from mcp.client.streamable_http import streamable_http_client

        async def verify(port):
            async with httpx2.AsyncClient(
                headers={"Authorization": f"Bearer {TOKEN}"}, trust_env=False
            ) as http_client:
                async with streamable_http_client(
                    f"http://{HOST}:{port}/mcp", http_client=http_client
                ) as (read, write, _session):
                    async with ClientSession(read, write) as client:
                        initialized = await client.initialize()
                        assert initialized.protocolVersion == "2026-07-28"
                        assert len((await client.list_tools()).tools) == 7
                        status = await client.call_tool("hcsuda_status", {})
                        assert json.loads(status.content[0].text)["product"] == "HCSUDA"

    else:
        from mcp import Client
        from mcp.client.streamable_http import streamable_http_client

        async def verify(port):
            async with httpx2.AsyncClient(
                headers={"Authorization": f"Bearer {TOKEN}"}, trust_env=False
            ) as http_client:
                transport = streamable_http_client(
                    f"http://{HOST}:{port}/mcp", http_client=http_client
                )
                async with Client(transport) as client:
                    assert client.protocol_version == "2026-07-28"
                    assert len((await client.list_tools()).tools) == 7
                    status = await client.call_tool("hcsuda_status", {})
                    assert json.loads(status.content[0].text)["product"] == "HCSUDA"

    with running_server("--experimental-mcp-http") as (port, _):
        anyio.run(verify, port)
    print(f"MCP_HTTP_SDK_SMOKE_PASS sdk={sdk_version}")


def translation_jobs():
    path = "/api/v1/jobs/translation-scan"
    source = b"__global__ void probe() {}"
    with running_server("--experimental-jobs") as (port, local):
        auth = local + f"Authorization: Bearer {TOKEN}\r\n"
        size = f"Content-Length: {len(source)}\r\n"
        assert request(port, "POST", path, local + size, source).startswith(b"HTTP/1.1 401 ")
        accepted = request(port, "POST", path, auth + size, source)
        assert accepted.startswith(b"HTTP/1.1 202 "), accepted
        job_id = json.loads(accepted.split(b"\r\n\r\n", 1)[1])["id"]
        job_path = f"/api/v1/jobs/{job_id}"
        assert f"Location: {job_path}\r\n".encode() in accepted

        for _ in range(10):
            polled = request(port, "GET", job_path, auth)
            assert polled.startswith(b"HTTP/1.1 200 "), polled
            snapshot = json.loads(polled.split(b"\r\n\r\n", 1)[1])
            if snapshot["state"] == "succeeded":
                break
            time.sleep(0.03)
        else:
            raise RuntimeError("translation job did not succeed")
        assert snapshot["report"]["bytes"] == len(source)
        assert request(port, "DELETE", job_path, auth).startswith(b"HTTP/1.1 409 ")

    with running_server() as (port, local):
        auth = local + f"Authorization: Bearer {TOKEN}\r\n"
        assert request(port, "POST", path, auth + size, source).startswith(b"HTTP/1.1 404 ")
    print("REST_TRANSLATION_JOBS_PASS")


def mcp_http_sdk_optional():
    """Optional experimental check: report an explicit SKIP instead of a crash.

    The local HTTP MCP endpoint requires the 2026-07-28 header protocol, which
    the pinned public SDK may not negotiate. A SKIP is not a PASS for G8.
    """
    try:
        mcp_http_sdk()
    except Exception as exc:
        detail = str(exc).splitlines()[0][:160]
        print(f"MCP_HTTP_SDK_SKIP {type(exc).__name__}: {detail}")


def openapi_all_routes_contract():
    """Exercise 100% of paths declared in docs/api/openapi.json over live loopback HTTP."""
    openapi_path = Path(__file__).resolve().parents[2] / "docs" / "api" / "openapi.json"
    spec = json.loads(openapi_path.read_text(encoding="utf-8"))
    expected_paths = set(spec["paths"].keys())
    covered = set()

    def code_of(resp: bytes) -> int:
        return int(resp.split(b" ", 2)[1])

    with running_server("--experimental-jobs", "--experimental-mcp-http",
                        "--lan", "--pairing-code", "135790", "--bind", "127.0.0.1") as (port, local):
        auth = local + f"Authorization: Bearer {TOKEN}\r\n"

        # 1. Health (public GET)
        assert code_of(request(port, "GET", "/api/v1/health", local)) == 200
        assert code_of(request(port, "POST", "/api/v1/health", auth)) == 404
        covered.add("/api/v1/health")

        # 2. Authenticated GET endpoints
        for p in [
            "/api/v1/version",
            "/api/v1/devices",
            "/api/v1/runtime/status",
            "/api/v1/memory/budget",
            "/api/v1/compatibility",
            "/api/v1/infer/probe",
            "/api/v1/hardware/profile",
            "/api/v1/models",
            "/api/v1/settings",
            "/api/v1/ide/tree",
            "/api/v1/kernels",
        ]:
            assert code_of(request(port, "GET", p, local)) == 401, p
            assert code_of(request(port, "GET", p, auth)) == 200, p
            assert code_of(request(port, "GET", p, auth + "Origin: http://evil.invalid\r\n")) == 403, p
            covered.add(p)

        # 3. Model inspect (409 when model_dir not configured, 401 without token)
        assert code_of(request(port, "GET", "/api/v1/models/inspect", local)) == 401
        assert code_of(request(port, "GET", "/api/v1/models/inspect", auth)) == 409
        covered.add("/api/v1/models/inspect")

        # 4. /ui/ (HTML)
        ui_resp = request(port, "GET", "/ui/", local)
        assert code_of(ui_resp) == 200 and b"HCSUDA" in ui_resp
        covered.add("/ui/")

        # 5. Settings POST + reset
        bad_cfg = b"{broken"
        assert code_of(request(port, "POST", "/api/v1/settings",
                               auth + f"Content-Length: {len(bad_cfg)}\r\n", bad_cfg)) == 400
        good_cfg = b'{"memory_cap_mib":1024}'
        assert code_of(request(port, "POST", "/api/v1/settings",
                               auth + f"Content-Length: {len(good_cfg)}\r\n", good_cfg)) == 200
        assert code_of(request(port, "POST", "/api/v1/settings/reset", local)) == 401
        assert code_of(request(port, "POST", "/api/v1/settings/reset", auth)) == 200
        covered.add("/api/v1/settings/reset")

        # 5b. Setup status + run (V21-002): authenticated, real probes, safe repair.
        assert code_of(request(port, "GET", "/api/v1/setup/status", local)) == 401
        setup_status = request(port, "GET", "/api/v1/setup/status", auth)
        assert code_of(setup_status) == 200
        assert b'"settings_ok":true' in setup_status and b'"reasons":[' in setup_status
        covered.add("/api/v1/setup/status")
        assert code_of(request(port, "POST", "/api/v1/setup/run", local)) == 401
        setup_run = request(port, "POST", "/api/v1/setup/run",
                            auth + "Content-Length: 2\r\n", b"{}")
        assert code_of(setup_run) == 200
        assert b'"directories_created":' in setup_run
        covered.add("/api/v1/setup/run")

        # 6. POST compute/translation/studio endpoints
        cu_src = b"__global__ void k(const float* a, const float* b, float* c, int n){ int i=blockIdx.x*blockDim.x+threadIdx.x; if(i<n) c[i]=a[i]+b[i]; }"
        for p in ["/api/v1/translation/scan", "/api/v1/translate/scan"]:
            assert code_of(request(port, "POST", p, local + f"Content-Length: {len(cu_src)}\r\n", cu_src)) == 401
            assert code_of(request(port, "POST", p, auth)) == 400
            assert code_of(request(port, "POST", p, auth + f"Content-Length: {len(cu_src)}\r\n", cu_src)) == 200
            covered.add(p)

        for p, valid_body in [
            ("/api/v1/studio/image-autofit", b'{"width":640,"height":480}'),
            ("/api/v1/studio/image-edit", b'{"op":"rotate90"}'),
            ("/api/v1/visuals/frame", b'{"width":64,"height":48,"mode":0,"backend":"auto"}'),
            ("/api/v1/qlora/train", b'{"steps":2}'),
            ("/api/v1/jev/triage", b'{"prompt":"Optimize SD-Turbo prompt for glass server","mode":"choice"}'),
            ("/api/v1/studio/sd-turbo-prompt", b'{"prompt":"dark glass server"}'),
            ("/api/v1/vlm/sort", b'{"prompt":"server","sharpness":0.9,"alignment":0.85}'),
            ("/api/v1/rsi/cycle", b'{"strategy":"ties"}'),
        ]:
            assert code_of(request(port, "POST", p, local + f"Content-Length: {len(valid_body)}\r\n", valid_body)) == 401
            assert code_of(request(port, "POST", p, auth + "Content-Length: 2\r\n", b"{x")) == 400
            valid_reply = request(port, "POST", p, auth + f"Content-Length: {len(valid_body)}\r\n", valid_body)
            assert code_of(valid_reply) == 200, valid_reply
            if p == "/api/v1/rsi/cycle":
                rsi = json.loads(valid_reply.split(b"\r\n\r\n", 1)[1])
                assert rsi["promoted"] is False and rsi["promotion_reason"] == "synthetic_training_only", rsi
            covered.add(p)

        # /api/v1/agent/stream (SSE text/event-stream)
        sse_body = b'{"prompt":"Check SD-Turbo lighting","mode":"prompter","lang":"en"}'
        assert code_of(request(port, "POST", "/api/v1/agent/stream", local + f"Content-Length: {len(sse_body)}\r\n", sse_body)) == 401
        assert code_of(request(port, "POST", "/api/v1/agent/stream", auth + "Content-Length: 2\r\n", b"{x")) == 400
        sse_resp = request(port, "POST", "/api/v1/agent/stream", auth + f"Content-Length: {len(sse_body)}\r\n", sse_body)
        assert code_of(sse_resp) == 200
        assert b"text/event-stream" in sse_resp and b"event: thought" in sse_resp and b"event: jev" in sse_resp
        covered.add("/api/v1/agent/stream")

        # /api/v1/studio/tts (accepts 200 when local model configured or 409 when unconfigured; rejects invalid voice/JSON with 400)
        bad_voice = b'{"voice":"../bad"}'
        assert code_of(request(port, "POST", "/api/v1/studio/tts", local + f"Content-Length: {len(bad_voice)}\r\n", bad_voice)) == 401
        assert code_of(request(port, "POST", "/api/v1/studio/tts", auth + f"Content-Length: {len(bad_voice)}\r\n", bad_voice)) == 400
        ok_tts = b'{"text":"Hi","voice":"af_bella"}'
        tts_code = code_of(request(port, "POST", "/api/v1/studio/tts", auth + f"Content-Length: {len(ok_tts)}\r\n", ok_tts, timeout=90))
        assert tts_code in (200, 409), f"unexpected tts status {tts_code}"
        covered.add("/api/v1/studio/tts")

        # 7. Mobile LAN endpoints (LAN mode on loopback; pairing is the only pre-auth endpoint)
        bad_code = b'{"code":"000000"}'
        assert code_of(request(port, "POST", "/api/v1/mobile/pair",
                               local + f"Content-Length: {len(bad_code)}\r\n", bad_code)) == 401
        good_code = b'{"code":"135790"}'
        pair = request(port, "POST", "/api/v1/mobile/pair",
                       local + f"Content-Length: {len(good_code)}\r\n", good_code)
        assert code_of(pair) == 200 and TOKEN.encode() in pair
        covered.add("/api/v1/mobile/pair")

        assert code_of(request(port, "GET", "/api/v1/mobile/status", local)) == 401
        assert code_of(request(port, "GET", "/api/v1/mobile/status", auth)) == 200
        covered.add("/api/v1/mobile/status")

        screen_body = b'{"width":32,"height":32,"mode":0,"backend":"auto"}'
        assert code_of(request(port, "POST", "/api/v1/mobile/screen",
                               local + f"Content-Length: {len(screen_body)}\r\n", screen_body)) == 401
        assert code_of(request(port, "POST", "/api/v1/mobile/screen",
                               auth + "Content-Length: 2\r\n", b"{x")) == 400
        screen = request(port, "POST", "/api/v1/mobile/screen",
                         auth + f"Content-Length: {len(screen_body)}\r\n", screen_body)
        assert code_of(screen) == 200 and b"rgba_base64" in screen
        covered.add("/api/v1/mobile/screen")

        vision_body = (b'{"image_base64":"iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJ'
                       b'AAAAC0lEQVR42mP8z8BQDwAEhQGAhKmMIQAAAABJRU5ErkJggg=="}')
        assert code_of(request(port, "POST", "/api/v1/mobile/vision",
                               local + f"Content-Length: {len(vision_body)}\r\n", vision_body)) == 401
        assert code_of(request(port, "POST", "/api/v1/mobile/vision",
                               auth + "Content-Length: 2\r\n", b"{x")) == 400
        vision = request(port, "POST", "/api/v1/mobile/vision",
                         auth + f"Content-Length: {len(vision_body)}\r\n", vision_body)
        assert code_of(vision) == 200 and b"frame_id" in vision and b"vlm_status" in vision
        covered.add("/api/v1/mobile/vision")

        pin_sse_body = b'{"prompt":"who are you","mode":"shwty","lang":"en","include_mobile_frame":true}'
        pin_sse_resp = request(port, "POST", "/api/v1/agent/stream",
                               auth + f"Content-Length: {len(pin_sse_body)}\r\n", pin_sse_body)
        assert code_of(pin_sse_resp) == 200 and b'"mobile_frame_attached":true' in pin_sse_resp

        voice_wav_b64 = "UklGRiQZAABXQVZFZm10IBAAAAABAAEAgD4AAAB9AAACABAAZGF0YQAZ" + ("A" * 8536)
        voice_body = f'{{"audio_wav_base64":"{voice_wav_b64}","language":"en"}}'.encode("utf-8")
        assert code_of(request(port, "POST", "/api/v1/mobile/voice",
                               local + f"Content-Length: {len(voice_body)}\r\n", voice_body)) == 401
        assert code_of(request(port, "POST", "/api/v1/mobile/voice",
                               auth + "Content-Length: 2\r\n", b"{x")) == 400
        voice = request(port, "POST", "/api/v1/mobile/voice",
                        auth + f"Content-Length: {len(voice_body)}\r\n", voice_body, timeout=60)
        assert code_of(voice) in (200, 409), f"unexpected voice status {voice[:160]}"
        covered.add("/api/v1/mobile/voice")

        # 8. Jobs endpoints
        job_post = request(port, "POST", "/api/v1/jobs/translation-scan",
                           auth + f"Content-Length: {len(cu_src)}\r\n", cu_src)
        assert code_of(job_post) == 202
        jid = json.loads(job_post.split(b"\r\n\r\n", 1)[1])["id"]
        assert code_of(request(port, "GET", f"/api/v1/jobs/{jid}", auth)) == 200
        assert code_of(request(port, "DELETE", f"/api/v1/jobs/{jid}", auth)) in (202, 409)
        covered.add("/api/v1/jobs/translation-scan")
        covered.add("/api/v1/jobs/{id}")

        # 9. MCP HTTP endpoint
        assert code_of(request(port, "GET", "/mcp", auth)) == 405
        mcp_body = json.dumps({
            "jsonrpc": "2.0", "id": 1, "method": "server/discover",
            "params": {"_meta": {"io.modelcontextprotocol/protocolVersion": "2026-07-28",
                                 "io.modelcontextprotocol/clientCapabilities": {}}}
        }).encode("utf-8")
        mcp_hdr = (auth + f"Content-Type: application/json\r\nContent-Length: {len(mcp_body)}\r\n"
                   + "MCP-Protocol-Version: 2026-07-28\r\nMcp-Method: server/discover\r\n")
        assert code_of(request(port, "POST", "/mcp", mcp_hdr, mcp_body)) == 200
        covered.add("/mcp")

        # 10. V11 inference adapters, LoopCD capability gate, and RSI 2.0 status
        adapters_resp = request(port, "GET", "/api/v1/inference/adapters", auth)
        assert code_of(adapters_resp) == 200 and b'"count":7' in adapters_resp
        covered.add("/api/v1/inference/adapters")

        loopcd_get = request(port, "GET", "/api/v1/inference/loopcd", auth)
        assert code_of(loopcd_get) == 200 and b'"supported":false' in loopcd_get
        assert code_of(request(port, "POST", "/api/v1/inference/loopcd", auth + "Content-Length: 2\r\n", b"{}")) == 409
        covered.add("/api/v1/inference/loopcd")

        rsi_status = request(port, "GET", "/api/v1/rsi/status", auth)
        assert code_of(rsi_status) == 200 and b"v11_integrity" in rsi_status
        covered.add("/api/v1/rsi/status")

        # 11. V21 setup endpoints and the fail-closed HF catalog surface
        setup = request(port, "GET", "/api/v1/setup/status", auth)
        assert code_of(setup) == 200 and b'"settings_ok"' in setup
        assert code_of(request(port, "GET", "/api/v1/setup/status", local)) == 401
        covered.add("/api/v1/setup/status")

        setup_run = request(port, "POST", "/api/v1/setup/run",
                            auth + "Content-Type: application/json\r\nContent-Length: 2\r\n", b"{}")
        assert code_of(setup_run) == 200 and b"directories_created" in setup_run
        assert code_of(request(port, "POST", "/api/v1/setup/run",
                               auth + "Content-Type: application/json\r\nContent-Length: 5\r\n",
                               b"[1,2]")) == 400
        covered.add("/api/v1/setup/run")

        # The catalog endpoints must fail closed BEFORE any network access when
        # the request itself is invalid (V21-NET-G1: no network without a valid,
        # authenticated, explicitly parameterized request).
        assert code_of(request(port, "GET", "/api/v1/models/hf/search", auth)) == 400
        assert code_of(request(port, "GET", "/api/v1/models/hf/search?q=qwen3&limit=999", auth)) == 400
        assert code_of(request(port, "GET", "/api/v1/models/hf/tree", auth)) == 400
        assert code_of(request(port, "POST", "/api/v1/models/hf/resolve",
                               auth + "Content-Type: application/json\r\nContent-Length: 2\r\n",
                               b"[1]")) == 400
        assert code_of(request(port, "GET", "/api/v1/models/hf/search", local)) == 401
        covered.add("/api/v1/models/hf/search")
        covered.add("/api/v1/models/hf/tree")
        covered.add("/api/v1/models/hf/resolve")

        # V21-005: download surface - no real network in tests; everything
        # asserted here fails closed before any bytes move.
        fit_resp = request(port, "GET", "/api/v1/models/hf/fit?bytes=1048576", auth)
        assert code_of(fit_resp) == 200 and b'"fit":"' in fit_resp
        assert code_of(request(port, "GET", "/api/v1/models/hf/fit", auth)) == 400
        assert code_of(request(port, "GET", "/api/v1/models/hf/fit?bytes=abc", auth)) == 400
        covered.add("/api/v1/models/hf/fit")

        assert code_of(request(port, "POST", "/api/v1/models/hf/download",
                               auth + "Content-Length: 0\r\n")) == 400
        dl_no_confirm = request(
            port, "POST", "/api/v1/models/hf/download",
            auth + "Content-Type: application/json\r\nContent-Length: 34\r\n",
            b'{"repo":"local/x","file":"m.gguf"}', timeout=10)
        assert code_of(dl_no_confirm) == 400 and b"confirm_required" in dl_no_confirm
        dl_traversal = request(
            port, "POST", "/api/v1/models/hf/download",
            auth + "Content-Type: application/json\r\nContent-Length: 54\r\n",
            b'{"repo":"local/x","file":"../esc.gguf","confirm":true}', timeout=10)
        assert code_of(dl_traversal) == 400
        covered.add("/api/v1/models/hf/download")

        dl_status = request(port, "GET", "/api/v1/models/hf/download/999999", auth, timeout=10)
        assert code_of(dl_status) == 404
        dl_malformed = request(port, "GET", "/api/v1/models/hf/download/abc", auth)
        assert code_of(dl_malformed) == 400
        assert code_of(request(port, "GET", "/api/v1/models/hf/download/1", local)) == 401
        covered.add("/api/v1/models/hf/download/{id}")

        skills = request(port, "GET", "/api/v1/skills", auth, timeout=10)
        assert code_of(skills) == 200 and b'"skills":[' in skills
        covered.add("/api/v1/skills")

        # V40-004: dllm frames endpoint was missing from openapi.json; now documented and covered.
        frames = request(port, "GET", "/api/v1/dllm/frames", auth, timeout=10)
        assert code_of(frames) == 200
        covered.add("/api/v1/dllm/frames")

    assert covered == expected_paths, f"missing={expected_paths - covered} extra={covered - expected_paths}"
    print(f"OPENAPI_LIVE_ROUTES_PASS covered={len(covered)}/{len(expected_paths)}")


def loopcd_candidate_is_not_runtime_support():
    with tempfile.TemporaryDirectory() as candidate_dir:
        candidate = Path(candidate_dir) / "looped-cli.exe"
        candidate.write_bytes(b"synthetic candidate fixture")
        for configured in (candidate, candidate.parent):
            with running_server(env_overrides={"HCS_LOOPED_CLI": str(configured)}) as (port, local):
                auth = local + f"Authorization: Bearer {TOKEN}\r\n"
                reply = request(port, "GET", "/api/v1/inference/adapters", auth)
                assert reply.startswith(b"HTTP/1.1 200 "), reply
                catalog = json.loads(reply.split(b"\r\n\r\n", 1)[1])
                row = next(adapter for adapter in catalog["adapters"] if adapter["name"] == "loopcd-looped")
                assert catalog["loopcd_eligible"] == [], catalog
                assert row["loopcd"]["supported"] is False, row
                assert row["loopcd"]["modes"] == [], row
                reply = request(port, "POST", "/api/v1/inference/loopcd",
                                auth + "Content-Length: 2\r\n", b"{}")
                assert reply.startswith(b"HTTP/1.1 409 "), reply
    print("LOOPCD_CANDIDATE_GATE_PASS")


def open_browser_flag_and_phone_status():
    flags_env = {"HCSUDA_NO_BROWSER": "1"}
    for flags, expected_lan in ((("--open-browser",), False),
                                (("--lan", "--open-browser"), True)):
        with running_server(*flags, env_overrides=flags_env) as (port, local):
            auth = local + f"Authorization: Bearer {TOKEN}\r\n"
            reply = request(port, "GET", "/api/v1/mobile/status", auth)
            assert reply.startswith(b"HTTP/1.1 200 "), reply
            state = json.loads(reply.split(b"\r\n\r\n", 1)[1])
            lan = state["lan"]
            assert lan["enabled"] is expected_lan, lan
            assert lan["port"] == port, lan
            if expected_lan:
                assert len(lan["pairing_code"]) == 6 and lan["pairing_code"].isdigit(), lan
                assert lan["bind_address"] == "0.0.0.0", lan
                assert lan["pairing_required"] is True, lan
            else:
                assert lan["pairing_code"] == "" and lan["pairing_required"] is False, lan
    print("OPEN_BROWSER_PHONE_STATUS_PASS scenarios=2")


def python_native_adapter_contract_agree():
    script = Path(__file__).resolve().parents[2] / "scripts" / "hcs_inference_adapters.py"
    fields = ("name", "modality", "env", "available", "resolved", "capabilities",
              "loopcd", "unsupported", "evidence")
    with tempfile.TemporaryDirectory() as fixture_dir:
        fixture = Path(fixture_dir)
        for name in ("llama-cli.exe", "looped-cli.exe", "python.exe"):
            (fixture / name).write_bytes(b"synthetic adapter fixture")
        env_names = ("HCS_LLAMA_CLI", "HCS_MTMD_CLI", "HCS_SD_CLI",
                     "HCS_WHISPER_CLI", "HCS_LOOPED_CLI")
        scenarios = (
            {name: str(fixture / "looped-cli.exe") for name in env_names},
            {**{name: "" for name in env_names},
             "PATH": str(fixture) + os.pathsep + os.environ.get("PATH", "")},
        )
        for overrides in scenarios:
            with running_server(env_overrides=overrides) as (port, local):
                auth = local + f"Authorization: Bearer {TOKEN}\r\n"
                reply = request(port, "GET", "/api/v1/inference/adapters", auth)
                assert reply.startswith(b"HTTP/1.1 200 "), reply
                native = json.loads(reply.split(b"\r\n\r\n", 1)[1])
            env = os.environ.copy()
            env.update(overrides)
            result = subprocess.run(
                [sys.executable, "-B", str(script), "--probe"],
                capture_output=True, env=env, check=True,
            )
            python = json.loads(result.stdout)
            assert native["count"] == python["count"] == 7, (native, python)
            assert native["loopcd_eligible"] == python["loopcd_eligible"] == []
            for native_row, python_row in zip(native["adapters"], python["adapters"]):
                for field in fields:
                    expected = python_row[field]
                    actual = native_row[field]
                    if field == "resolved" and os.name == "nt":
                        expected = {**expected, "path": os.path.normcase(expected["path"])}
                        actual = {**actual, "path": os.path.normcase(actual["path"])}
                    assert actual == expected, (field, native_row, python_row)
    print("PYTHON_NATIVE_ADAPTER_CONTRACT_AGREE_PASS scenarios=2 adapters=7")


if __name__ == "__main__":
    main()
    mcp_http()
    mcp_http_local_client()
    translation_jobs()
    loopcd_candidate_is_not_runtime_support()
    open_browser_flag_and_phone_status()
    python_native_adapter_contract_agree()
    openapi_all_routes_contract()
    if "--with-sdk" in sys.argv[2:]:
        mcp_http_sdk_optional()
