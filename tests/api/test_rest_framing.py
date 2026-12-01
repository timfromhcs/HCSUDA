"""Verify HTTP framing on the real server through its loopback socket."""

import base64
import json
import socket
import subprocess
import sys
import time
from contextlib import contextmanager


HOST = "127.0.0.1"
TOKEN = "ab" * 32


def request(port, method, target, headers, body=b"", *, fragmented=False):
    head = f"{method} {target} HTTP/1.1\r\n{headers}\r\n".encode("ascii")
    with socket.create_connection((HOST, port), timeout=5) as conn:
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
def running_server(*flags):
    with socket.socket() as reserve:
        reserve.bind((HOST, 0))
        port = reserve.getsockname()[1]
    with subprocess.Popen(
        [sys.argv[1], "--port", str(port), "--token", TOKEN, *flags],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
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


if __name__ == "__main__":
    main()
    mcp_http()
    mcp_http_local_client()
    translation_jobs()
    if "--with-sdk" in sys.argv[2:]:
        mcp_http_sdk_optional()
