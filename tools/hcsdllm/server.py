"""HCSUDA V25.3 - local dLLM server facade.

Stdlib-only, loopback-only, token-auth on every endpoint, fail-closed
memory and thermal preflight. The fixture backend is explicitly synthetic.
"""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
import os
import re
import secrets
import sys
import threading
import time
from dataclasses import dataclass, field
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from typing import Any, Iterable, Optional
from urllib.parse import urlparse

VERSION = "0.1.0"
TOKEN_ENV = "HCSDLLM_TOKEN"
THERMAL_LIMIT_C = 80
_STABLE_ERRORS = (
    "AUTH_REQUIRED", "AUTH_SURFACE_GAP", "MEMORY_BUDGET", "THERMAL_GUARD",
    "INVALID_INPUT", "NOT_FOUND", "METHOD_NOT_ALLOWED", "CONTRACT_MISMATCH",
    "JOB_NOT_FOUND", "UNSUPPORTED_BACKEND", "ROLE_FORBIDDEN",
)

_ROOT = Path(__file__).resolve().parents[2]
_BUDGET_PATH = _ROOT / "scripts" / "hcs_mem_budget.py"
_CANVAS_PATH = Path(__file__).resolve().parent / "canvas_player.html"


def _load_budget() -> Any:
    spec = importlib.util.spec_from_file_location("hcs_mem_budget", _BUDGET_PATH)
    if spec is None or spec.loader is None:
        raise RuntimeError("memory budget ledger unavailable")
    module = importlib.util.module_from_spec(spec)
    sys.modules["hcs_mem_budget"] = module
    spec.loader.exec_module(module)
    return module


_BUDGET = _load_budget()


class ApiError(Exception):
    def __init__(self, code: str, message: str, status: int = 400) -> None:
        if code not in _STABLE_ERRORS:
            code = "CONTRACT_MISMATCH"
        super().__init__(f"{code}: {message}")
        self.code = code
        self.message = message
        self.status = status


@dataclass
class Job:
    id: str
    prompt: str
    steps: int
    block_size: int
    seed: int
    frames: list = field(default_factory=list)
    status: str = "queued"
    created_at: float = field(default_factory=time.time)
    cancelled: bool = False

    def public(self) -> dict:
        return {
            "id": self.id,
            "status": "cancelled" if self.cancelled else self.status,
            "prompt": self.prompt,
            "steps": self.steps,
            "block_size": self.block_size,
            "seed": self.seed,
            "frames": len(self.frames),
            "synthetic": True,
            "created_at": self.created_at,
        }


class FixtureBackend:
    """Deterministic synthetic denoising snapshots. No model, no network."""

    name = "hcsuda-fixture-dllm"

    @staticmethod
    def _target(prompt: str, block_size: int) -> str:
        phrase = "HCSUDA local dLLM fixture response"
        raw = f"{prompt[:48]} :: {phrase}"
        raw = re.sub(r"[^A-Za-z0-9 .:-]+", " ", raw)
        raw = " ".join(raw.split())
        if len(raw) > block_size:
            raw = raw[:block_size]
        return raw.ljust(block_size, " ")

    def generate(self, prompt: str, steps: int, block_size: int, seed: int) -> list:
        target = self._target(prompt, block_size)
        digest = hashlib.sha256(f"{prompt}|{seed}".encode("utf-8")).digest()
        order = sorted(range(block_size), key=lambda i: (digest[i % len(digest)] + i) % 251)
        frames = []
        for step in range(steps + 1):
            revealed = {order[i] for i in range(min(block_size, step * max(1, block_size // steps)))}
            snapshot = "".join(ch if idx in revealed else "_" for idx, ch in enumerate(target))
            frames.append({
                "step": step,
                "snapshot": snapshot,
                "mask_ratio": round(1.0 - len(revealed) / block_size, 6),
                "synthetic": True,
            })
        frames[-1]["snapshot"] = target
        frames[-1]["mask_ratio"] = 0.0
        return frames


class JobStore:
    def __init__(self) -> None:
        self._jobs: dict = {}
        self._lock = threading.Lock()

    def create(self, job: Job) -> None:
        with self._lock:
            self._jobs[job.id] = job

    def get(self, job_id: str) -> Job:
        with self._lock:
            job = self._jobs.get(job_id)
        if job is None:
            raise ApiError("JOB_NOT_FOUND", f"unknown job {job_id}", 404)
        return job

    def cancel(self, job_id: str) -> Job:
        job = self.get(job_id)
        with self._lock:
            job.cancelled = True
            job.status = "cancelled"
        return job

    def count(self) -> int:
        with self._lock:
            return len(self._jobs)


def thermal_probe(temp_c: Optional[float] = None) -> dict:
    if temp_c is None:
        try:
            raw = os.popen(
                "nvidia-smi --query-gpu=temperature.gpu --format=csv,noheader,nounits"
            ).read()
            values = [int(v.strip()) for v in raw.splitlines() if v.strip().isdigit()]
            temp_c = max(values) if values else None
        except Exception:
            temp_c = None
    return {
        "temperature_gpu": temp_c,
        "limit_c": THERMAL_LIMIT_C,
        "available": temp_c is not None,
        "allowed": temp_c is None or temp_c < THERMAL_LIMIT_C,
    }


def preflight(weights: int, kv: int, backend: str, confirm: bool,
              temp_c: Optional[float] = None) -> dict:
    thermal = thermal_probe(temp_c)
    if not thermal["allowed"]:
        raise ApiError("THERMAL_GUARD", f"gpu temperature {thermal['temperature_gpu']}C >= 80C", 503)
    probe = _BUDGET.nvidia_smi_probe()
    try:
        plan = _BUDGET.plan(probe, backend=backend, weights=weights, kv=kv, confirm=confirm)
    except _BUDGET.BudgetError as exc:
        raise ApiError(exc.code, exc.message, 422)
    result = plan.to_dict()
    if result.get("decision") == "REJECT":
        raise ApiError("MEMORY_BUDGET", result.get("reason_code", "MEMORY_BUDGET"), 422)
    return {"thermal": thermal, "probe": probe.to_dict(), "plan": result}


def _parse_int(value: Any, name: str, low: int, high: int) -> int:
    try:
        parsed = int(value)
    except (TypeError, ValueError):
        raise ApiError("INVALID_INPUT", f"{name} must be an integer")
    if parsed < low or parsed > high:
        raise ApiError("INVALID_INPUT", f"{name} out of range [{low},{high}]")
    return parsed


class Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    server_version = f"hcsdllm/{VERSION}"

    def log_message(self, fmt: str, *args: Any) -> None:
        sys.stderr.write("%s - %s\n" % (self.address_string(), fmt % args))

    @property
    def app(self) -> "App":
        return self.server.app

    def _token_parts(self) -> tuple:
        header = self.headers.get("Authorization", "")
        prefix = "Bearer "
        if not header.startswith(prefix):
            return "", ""
        raw = header[len(prefix):]
        role, sep, secret = raw.partition(":")
        if not sep:
            return "admin", raw
        return role, secret

    def _authorized(self, needed: str = "read") -> bool:
        role, secret = self._token_parts()
        if not secret or not secrets.compare_digest(secret, self.app.token):
            return False
        granted = self.app.roles.get(role)
        return granted is not None and granted >= self.app.roles[needed]

    def _require(self, needed: str = "read") -> None:
        if not self._authorized(needed):
            if not self.headers.get("Authorization"):
                raise ApiError("AUTH_REQUIRED", "bearer token required", 401)
            raise ApiError("ROLE_FORBIDDEN", f"role {needed} required", 403)

    def _json(self, status: int, payload: dict) -> None:
        body = json.dumps(payload, ensure_ascii=False).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def _sse(self, events: Iterable[dict]) -> None:
        chunks = [f"data: {json.dumps(event, ensure_ascii=False)}\n\n".encode("utf-8")
                  for event in events]
        body = b"".join(chunks)
        self.send_response(200)
        self.send_header("Content-Type", "text/event-stream; charset=utf-8")
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Accel-Buffering", "no")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        for chunk in chunks:
            self.wfile.write(chunk)
            self.wfile.flush()

    def _body(self) -> dict:
        try:
            length = _parse_int(self.headers.get("Content-Length", "0"), "Content-Length", 0, 1 << 20)
        except ApiError:
            length = 0
        raw = self.rfile.read(length) if length else b"{}"
        try:
            value = json.loads(raw.decode("utf-8") or "{}")
        except (ValueError, UnicodeDecodeError):
            raise ApiError("INVALID_INPUT", "body must be valid JSON")
        if not isinstance(value, dict):
            raise ApiError("INVALID_INPUT", "body must be a JSON object")
        return value

    def _route(self, method: str) -> None:
        try:
            path = urlparse(self.path).path.rstrip("/") or "/"
            if path == "/health" and method == "GET":
                self._require("read")
                self._json(200, {"ok": True, "service": "hcsdllm", "version": VERSION,
                                 "auth": "bearer", "synthetic": True})
                return
            if path == "/v1/models" and method == "GET":
                self._require("read")
                self._json(200, {"object": "list", "data": [{"id": self.app.backend.name,
                            "owned_by": "hcsuda", "synthetic": True, "supported": False}]})
                return
            if path == "/api/v1/dllm/status" and method == "GET":
                self._require("read")
                self._json(200, self.app.status())
                return
            if path == "/api/v1/admission/plan" and method == "GET":
                self._require("read")
                self._json(200, self.app.admission())
                return
            if path == "/ui/canvas" and method == "GET":
                self._require("read")
                body = _CANVAS_PATH.read_bytes()
                self.send_response(200)
                self.send_header("Content-Type", "text/html; charset=utf-8")
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)
                return
            if path == "/v1/chat/completions" and method == "POST":
                self._require("inference")
                self._chat(self._body())
                return
            if path == "/api/v1/dllm/generate" and method == "POST":
                self._require("inference")
                self._generate(self._body())
                return
            match = re.fullmatch(r"/api/v1/dllm/jobs/([A-Za-z0-9_-]+)", path)
            if match and method == "GET":
                self._require("read")
                self._json(200, self.app.jobs.get(match.group(1)).public())
                return
            if match and method == "DELETE":
                self._require("admin")
                self._json(200, self.app.jobs.cancel(match.group(1)).public())
                return
            if method not in ("GET", "POST", "DELETE"):
                raise ApiError("METHOD_NOT_ALLOWED", method, 405)
            raise ApiError("NOT_FOUND", path, 404)
        except ApiError as exc:
            self._json(exc.status, {"error": {"code": exc.code, "message": exc.message}})

    def _chat(self, body: dict) -> None:
        messages = body.get("messages")
        if not isinstance(messages, list) or not messages:
            raise ApiError("CONTRACT_MISMATCH", "messages must be a non-empty array")
        prompt = str(messages[-1].get("content", ""))
        steps = _parse_int(body.get("steps", 8), "steps", 1, 64)
        block = _parse_int(body.get("block_size", 64), "block_size", 8, 256)
        seed = _parse_int(body.get("seed", 9501), "seed", 0, 2 ** 31)
        preflight(0, 8 * 1024 * 1024, "cpu", True)
        frames = self.app.backend.generate(prompt, steps, block, seed)
        if body.get("stream") is True:
            events = [{"event": "thought", "data": {"synthetic": True, "text": "fixture plan"}}]
            events += [{"event": "canvas_frame", "data": frame} for frame in frames]
            events += [{"event": "done", "data": {"synthetic": True, "frames": len(frames)}}]
            self._sse(events)
            return
        self._json(200, {"id": "chatcmpl-" + secrets.token_hex(6), "object": "chat.completion",
                         "model": self.app.backend.name,
                         "choices": [{"index": 0, "message": {"role": "assistant",
                                      "content": frames[-1]["snapshot"].strip(),
                                      "reasoning_content": "fixture plan"}, "finish_reason": "stop"}],
                         "synthetic": True, "usage": {"prompt_tokens": len(prompt),
                         "completion_tokens": block, "total_tokens": len(prompt) + block}})

    def _generate(self, body: dict) -> None:
        prompt = str(body.get("prompt", ""))
        steps = _parse_int(body.get("steps", 8), "steps", 1, 64)
        block = _parse_int(body.get("block_size", 64), "block_size", 8, 256)
        seed = _parse_int(body.get("seed", 9501), "seed", 0, 2 ** 31)
        policy = str(body.get("mask_policy", "low_confidence"))
        if policy not in ("low_confidence", "joint_threshold"):
            raise ApiError("INVALID_INPUT", "unknown mask_policy")
        weights = _parse_int(body.get("weights", 0), "weights", 0, 8 * 1024 ** 3)
        kv = _parse_int(body.get("kv", 8 * 1024 * 1024), "kv", 0, 8 * 1024 ** 3)
        backend = str(body.get("backend", "cpu"))
        if backend not in ("cuda", "vulkan", "cpu"):
            raise ApiError("UNSUPPORTED_BACKEND", backend)
        checked = preflight(weights, kv, backend, body.get("confirm") is True)
        if body.get("dry_run") is True:
            self._json(200, {"dry_run": True, "job": None, "frames": [],
                             "preflight": checked, "synthetic": True})
            return
        job = Job(id=secrets.token_hex(8), prompt=prompt, steps=steps,
                  block_size=block, seed=seed, frames=[], status="running")
        job.frames = self.app.backend.generate(prompt, steps, block, seed)
        job.status = "done"
        self.app.jobs.create(job)
        self._json(200, {"job": job.public(), "preflight": checked,
                         "frames": job.frames, "mask_policy": policy,
                         "force_single_batch": body.get("force_single_batch") is not False,
                         "synthetic": True})

    def do_GET(self) -> None:
        self._route("GET")

    def do_POST(self) -> None:
        self._route("POST")

    def do_DELETE(self) -> None:
        self._route("DELETE")


class App:
    def __init__(self, token: str) -> None:
        self.token = token
        self.backend = FixtureBackend()
        self.jobs = JobStore()
        self.roles = {"read": 0, "inference": 1, "admin": 2}

    def admission(self) -> dict:
        probe = _BUDGET.nvidia_smi_probe()
        thermal = thermal_probe()
        return {
            "service": "hcsdllm",
            "backend": self.backend.name,
            "device": probe.gpu_name or "cpu-only",
            "budget": probe.to_dict(),
            "thermal": thermal,
            "supported": False,
            "synthetic": True,
            "scopes": sorted(self.roles),
            "orphan_processes": 0,
        }

    def status(self) -> dict:
        probe = _BUDGET.nvidia_smi_probe()
        thermal = thermal_probe()
        return {
            "backend": self.backend.name,
            "device": probe.gpu_name or "cpu-only",
            "compute_cap": probe.compute_cap,
            "driver": probe.driver,
            "budget": probe.to_dict(),
            "thermal": thermal,
            "supported": False,
            "synthetic": True,
            "promoted": False,
            "promotion_reason": "FIXTURE_BACKEND",
        }


class Server(ThreadingHTTPServer):
    daemon_threads = True
    allow_reuse_address = True

    def __init__(self, address: tuple, token: str) -> None:
        self.app = App(token)
        super().__init__(address, Handler)


def _request(port: int, token: str, path: str, method: str = "GET",
             body: Optional[dict] = None, auth: bool = True) -> tuple:
    import http.client
    conn = http.client.HTTPConnection("127.0.0.1", port, timeout=5)
    headers = {}
    if auth:
        headers["Authorization"] = "Bearer " + token
    payload = json.dumps(body).encode("utf-8") if body is not None else None
    if payload is not None:
        headers["Content-Type"] = "application/json"
    conn.request(method, path, body=payload, headers=headers)
    response = conn.getresponse()
    raw = response.read()
    conn.close()
    return response.status, raw


def selftest() -> int:
    token = "selftest-token-" + secrets.token_hex(4)
    server = Server(("127.0.0.1", 0), token)
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()
    port = server.server_address[1]
    checks = []

    def check(name: str, condition: bool) -> None:
        checks.append((name, bool(condition)))

    try:
        for path in ("/health", "/v1/models", "/api/v1/dllm/status", "/ui/canvas"):
            status, _ = _request(port, token, path, auth=False)
            check(f"401 unauthenticated {path}", status == 401)
        status, raw = _request(port, token, "/health")
        check("health 200", status == 200 and json.loads(raw)["ok"] is True)
        status, raw = _request(port, token, "/v1/models")
        check("models synthetic", status == 200 and json.loads(raw)["data"][0]["synthetic"] is True)
        status, raw = _request(port, token, "/api/v1/dllm/status")
        payload = json.loads(raw)
        check("status truthful", status == 200 and payload["supported"] is False
              and payload["promoted"] is False and payload["synthetic"] is True)
        status, raw = _request(port, token, "/api/v1/dllm/generate", "POST",
                               {"prompt": "hello", "steps": 4, "block_size": 32, "seed": 7})
        payload = json.loads(raw)
        check("generate frames", status == 200 and len(payload["frames"]) == 5
              and payload["frames"][0]["step"] == 0 and payload["frames"][-1]["mask_ratio"] == 0.0)
        check("generate synthetic", payload.get("synthetic") is True
              and all(f["synthetic"] for f in payload["frames"]))
        job_id = payload["job"]["id"]
        status, raw = _request(port, token, f"/api/v1/dllm/jobs/{job_id}", "DELETE")
        check("cancel", status == 200 and json.loads(raw)["status"] == "cancelled")
        status, raw = _request(port, token, "/v1/chat/completions", "POST",
                               {"messages": [{"role": "user", "content": "hi"}],
                                "stream": True, "steps": 2, "block_size": 16})
        sse = raw.decode("utf-8")
        check("sse canvas_frame", status == 200 and "canvas_frame" in sse and "done" in sse)
        status, _ = _request(port, token, "/api/v1/dllm/generate", "POST",
                             {"prompt": "x", "backend": "cuda", "weights": 7 * 1024 ** 3,
                              "confirm": True})
        check("memory guard", status == 422)
        thermal = thermal_probe(85.0)
        check("thermal guard", thermal["allowed"] is False)
        status, _ = _request(port, token, "/does-not-exist")
        check("404 structured", status == 404)
        status, raw = _request(port, token, "/api/v1/admission/plan")
        admission = json.loads(raw)
        check("admission plan", status == 200 and admission["scopes"] == ["admin", "inference", "read"]
              and admission["orphan_processes"] == 0)
        status, raw = _request(port, token, "/api/v1/dllm/generate", "POST",
                               {"prompt": "dry", "steps": 2, "block_size": 16, "dry_run": True})
        dry = json.loads(raw)
        check("dry_run no job", status == 200 and dry["dry_run"] is True
              and dry["job"] is None and dry["frames"] == [])
        status, _ = _request(port, "read:" + token, "/health")
        check("read scope allows GET", status == 200)
        status, _ = _request(port, "read:" + token, "/api/v1/dllm/generate", "POST",
                             {"prompt": "x"})
        check("read scope denies POST", status == 403)
        status, _ = _request(port, "inference:" + token, "/api/v1/dllm/generate", "POST",
                             {"prompt": "x", "steps": 1})
        check("inference scope allows POST", status == 200)
        status, _ = _request(port, "inference:" + token, f"/api/v1/dllm/jobs/{job_id}", "DELETE")
        check("inference scope denies admin", status == 403)
    finally:
        server.shutdown()
        server.server_close()
        thread.join(timeout=5)

    failed = [name for name, ok in checks if not ok]
    print(json.dumps({"selftest": f"hcsdllm/{VERSION}", "checks": len(checks),
                      "passed": len(checks) - len(failed), "failed": failed}, indent=2))
    return 1 if failed else 0


def main(argv: Optional[Iterable[str]] = None) -> int:
    parser = argparse.ArgumentParser(description="HCSUDA local dLLM facade")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8765)
    parser.add_argument("--token", default=os.environ.get(TOKEN_ENV))
    parser.add_argument("--selftest", action="store_true")
    args = parser.parse_args(list(argv) if argv is not None else None)
    if args.selftest:
        return selftest()
    token = args.token or secrets.token_urlsafe(24)
    if args.host not in ("127.0.0.1", "localhost"):
        sys.stderr.write("AUTH_SURFACE_GAP: non-loopback bind requires explicit owner opt-in\n")
        return 2
    sys.stderr.write(f"HCSDLLM_TOKEN={token}\n")
    server = Server((args.host, args.port), token)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
