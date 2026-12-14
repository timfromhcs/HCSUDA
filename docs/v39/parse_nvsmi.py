import pathlib
import re

t = pathlib.Path(r"C:\Users\t666m\AppData\Local\Temp\opencode\nvsmi.txt").read_text(errors="ignore")
for m in re.finditer(r"Product Name\s+:\s+(.+)", t):
    start = m.start()
    seg = t[start:start+600]
    dm = re.search(r"Driver Model\s*\n\s*Current\s+:\s+(\S+)\s*\n\s*Pending\s+:\s+(\S+)", seg)
    print(m.group(1).strip(), "->", dm.groups() if dm else "no-match")
