import re
import urllib.request

ui = urllib.request.urlopen("http://127.0.0.1:18766/ui/", timeout=10).read().decode("utf-8", "ignore")
m = re.search(r"(?:TOKEN|token)\s*=\s*['\"]([0-9a-f]{16,})['\"]", ui) or re.search(r"Bearer\s+([0-9a-f]{16,})", ui)
token = m.group(1) if m else ""
print("token_found:", bool(token), "len:", len(token))
req = urllib.request.Request(
    "http://127.0.0.1:18766/api/v1/agent/stream",
    data=b'{"prompt":"hello"}',
    headers={"Content-Type": "application/json", "Authorization": f"Bearer {token}"},
    method="POST",
)
with urllib.request.urlopen(req, timeout=15) as r:
    print("status:", r.status)
    print("transfer-encoding:", r.headers.get("Transfer-Encoding"))
    print("content-type:", r.headers.get("Content-Type"))
    body = r.read().decode("utf-8", "ignore")
    print("events:", body.count("event:"))
    print(body[:400])
