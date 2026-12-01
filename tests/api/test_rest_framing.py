"""Verify HTTP framing on the real server through its loopback socket."""

import json
import socket
import subprocess
import sys
import time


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


def main():
    with socket.socket() as reserve:
        reserve.bind((HOST, 0))
        port = reserve.getsockname()[1]
    with subprocess.Popen(
        [sys.argv[1], "--port", str(port), "--token", TOKEN],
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
        finally:
            server.terminate()
    print("REST_HTTP_FRAMING_PASS")


if __name__ == "__main__":
    main()
