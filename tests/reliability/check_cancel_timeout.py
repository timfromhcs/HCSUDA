"""Bounded cancel/timeout check for local translation jobs and MCP stdio.

Uses only the Python standard library. All iteration counts and timeouts are fixed
so the check cannot become an unbounded soak.
"""

import json
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tests" / "api"))
from test_rest_framing import HOST, TOKEN, request, running_server  # noqa: E402


def submit(port, source, local):
    auth = local + f"Authorization: Bearer {TOKEN}\r\n"
    size = f"Content-Length: {len(source)}\r\n"
    reply = request(port, "POST", "/api/v1/jobs/translation-scan", auth + size, source)
    status = int(reply.split(b" ", 2)[1])
    body = json.loads(reply.split(b"\r\n\r\n", 1)[1])
    return status, body


def poll(port, job_id, auth, attempts=20, delay=0.05):
    states = []
    for _ in range(attempts):
        reply = request(port, "GET", f"/api/v1/jobs/{job_id}", auth)
        status = int(reply.split(b" ", 2)[1])
        body = json.loads(reply.split(b"\r\n\r\n", 1)[1])
        states.append(body["state"])
        if body["state"] in ("cancelled", "succeeded", "failed"):
            return status, body, states
        time.sleep(delay)
    return status, body, states


def process_count(name):
    output = subprocess.check_output(
        ["tasklist", "/FI", f"IMAGENAME eq {name}"], text=True, errors="ignore"
    )
    return sum(1 for line in output.splitlines() if name.lower() in line.lower())


def main(rest_exe, mcp_exe):
    rest_before = process_count("hcsbridge-rest.exe")
    mcp_before = process_count("hcsbridge-mcp.exe")
    large_source = b"// bounded cancel fixture\n" * 2400
    small_source = b"__global__ void probe() {}"
    assert len(large_source) < (64 << 10)

    with running_server("--experimental-jobs") as (port, local):
        auth = local + f"Authorization: Bearer {TOKEN}\r\n"
        submitted = [submit(port, large_source, local) for _ in range(8)]
        second_status, second = submit(port, small_source, local)
        assert all(status == 202 for status, _ in submitted) and second_status == 202
        assert second["id"] not in {body["id"] for _, body in submitted}

        cancel_reply = request(port, "DELETE", f"/api/v1/jobs/{second['id']}", auth)
        cancel_status = int(cancel_reply.split(b" ", 2)[1])
        cancel_body = json.loads(cancel_reply.split(b"\r\n\r\n", 1)[1])
        # A tiny scan can complete before the cancel lands; that is a legitimate
        # outcome, not a failure. What must hold is that cancellation is bounded
        # and the job reaches a coherent terminal state.
        cancelled = cancel_status == 202 and cancel_body.get("cancellation_requested") is True
        already_terminal = cancel_status == 200 and cancel_body.get("state") in (
            "succeeded", "failed", "cancelled")
        assert cancelled or already_terminal, cancel_body

        final_status, final_body, states = poll(port, second["id"], auth)
        expected_state = "cancelled" if cancelled else cancel_body.get("state")
        assert final_status == 200 and final_body["state"] == expected_state, states
        missing = request(port, "GET", "/api/v1/jobs/999999", auth)
        assert missing.startswith(b"HTTP/1.1 404 ")

        mcp_result = subprocess.run(
            [sys.executable, str(ROOT / "tests" / "mcp" / "test_stdio.py"), mcp_exe],
            capture_output=True,
            text=True,
            timeout=30,
        )
        assert mcp_result.returncode == 0, mcp_result.stderr[-500:]

    time.sleep(0.2)
    rest_after = process_count("hcsbridge-rest.exe")
    mcp_after = process_count("hcsbridge-mcp.exe")
    assert rest_after <= rest_before, (rest_before, rest_after)
    assert mcp_after <= mcp_before, (mcp_before, mcp_after)

    evidence = {
        "commit": "d4aae3e",
        "date": "2026-12-01",
        "socket_timeout_seconds": 5,
        "large_source_bytes": len(large_source),
        "jobs": [body["id"] for _, body in submitted] + [second["id"]],
        "cancel_status": cancel_status,
        "observed_states": states,
        "final_state": final_body["state"],
        "mcp_stdio_exit": mcp_result.returncode,
        "orphan_rest_delta": rest_after - rest_before,
        "orphan_mcp_delta": mcp_after - mcp_before,
        "result": "PASS",
    }
    print(json.dumps(evidence, sort_keys=True))
    out = ROOT / "artifacts" / "v9" / "d4aae3e" / "reliability" / "cancel-timeout.json"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(evidence, indent=2, sort_keys=True) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
