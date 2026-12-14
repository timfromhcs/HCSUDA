import json
import re
import urllib.request

ui = urllib.request.urlopen("http://127.0.0.1:18765/ui/", timeout=10).read().decode("utf-8", "ignore")
m = re.search(r"(?:TOKEN|token)\s*=\s*['\"]([0-9a-f]{16,})['\"]", ui) or re.search(r"Bearer\s+([0-9a-f]{16,})", ui)
token = m.group(1) if m else ""
req = urllib.request.Request(
    "http://127.0.0.1:18765/api/v1/rsi/status",
    headers={"Authorization": f"Bearer {token}"})
with urllib.request.urlopen(req, timeout=10) as r:
    body = json.loads(r.read().decode())
    print("status:", r.status)
    print("training:", json.dumps(body.get("training")))
    print("gate:", body.get("gate"), "promotion_enabled:", body.get("promotion_enabled"))
