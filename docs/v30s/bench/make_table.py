import json

rows = []
for f, label in [
    ("docs/v30s/bench/vulkan-p400-20261214.json", "Vulkan Quadro P400"),
    ("docs/v30s/bench/device1-20261214.json", "CPU Xeon E5-1620"),
]:
    for k in json.load(open(f, encoding="utf-8")):
        rows.append((label, k))

out = [
    "# V30S Benchmarks — fresh 2026-12-14",
    "",
    "Protocol: hcsbench --reps 30 --warmup 5, wall_clock_submit_and_wait, verified=true rows. Raw JSON in this directory (vulkan-p400-20261214.json, device1-20261214.json). nvidia-smi snapshot at bench time: Tesla P4 30C/9MiB idle, Quadro P400 38C.",
    "",
    "| Backend | Kernel | Shape | Median ms | GB/s | GFLOP/s |",
    "|---|---|---|---:|---:|---:|",
]
for label, k in rows:
    out.append(
        f"| {label} | {k['kernel']} | {k['shape']} | {k['median_ms']:.4f} | {k['gb_per_s']:.3f} | {k['gflop_per_s']:.3f} |"
    )
out += [
    "",
    "Timing includes submit+wait overhead (no timestamp queries — known limitation in docs/KNOWN_LIMITATIONS.md). Historical v27 numbers remain in docs/v27/BENCHMARK_PROOF.md and are not averaged with these.",
    "",
    "*Made with love by HCSMedia & timfromhcs.*",
]
open("docs/v30s/BENCHMARKS.md", "w", encoding="utf-8").write("\n".join(out) + "\n")
print("rows", len(rows))
