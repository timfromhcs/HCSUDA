import sys
import xml.etree.ElementTree as ET

path = sys.argv[1]
out = []
for n in ET.parse(path).iter():
    txt = (n.get("text") or "").strip()
    if txt:
        out.append(f"{txt[:120]!r} bounds={n.get('bounds')} click={n.get('clickable')}")
open("docs/v39/ui-parsed.txt", "w", encoding="utf-8").write("\n".join(out))
print("lines", len(out))
