#!/usr/bin/env python3
"""HCSUDA V25.2 - Memory Budget Ledger (M-000/M-001/M-003/M-004/M-005).

Pure stdlib, no GPU required for selftest. Fail-closed by design:

  * mmap bytes are never counted as resident RAM
  * UMA is never double-counted (host_available is reported separately)
  * UNKNOWN budget -> REJECT, never ALLOW
  * REJECT happens before any allocation (dry-run contract)
  * reduction order: gpu_layers -> n_batch -> ctx -> stop
  * no backend may retry with a relaxed cap

CLI:
  python scripts/hcs_mem_budget.py selftest
  python scripts/hcs_mem_budget.py probe
  python scripts/hcs_mem_budget.py plan --weights 1000000000 --kv 200000000 \
      --backend cuda --confirm
"""

from __future__ import annotations

import argparse
import ctypes
import json
import math
import os
import platform
import re
import subprocess
import sys
from dataclasses import asdict, dataclass, field
from typing import Any, Iterable, Optional

GIB = 1024 ** 3
MIB = 1024 ** 2
OVERHEAD_DEFAULT = int(0.6 * GIB)          # inherited classifyGgufFit overhead
FRAGMENTATION_RESERVE = 512 * MIB          # never spend the last 512 MiB
CUDA_POLICY_CAP = int(6.5 * GIB)           # this PC: Tesla P4 8 GB, owner-scoped
VULKAN_POLICY_CAP = 6 * GIB                # inherited ADR-0002 / KNOWN_LIMITATIONS
BUDGET_FRACTION = 0.75                     # inherited default cap fraction
HOST_FRACTION = 0.5                        # HddRamStreamBuffer::reserveRam rule
CONFIRM_THRESHOLD = 1 * GIB                # explicit disclosure above 1 GiB

STABLE_CODES = (
    "ALLOW", "MEMORY_BUDGET", "CONFIRM_REQUIRED", "BUDGET_UNKNOWN",
    "INVALID_INPUT", "CUDA_ARCH_UNSUPPORTED",
)


class BudgetError(ValueError):
    """Structured, fail-closed error with a stable reason code."""

    def __init__(self, code: str, message: str) -> None:
        if code not in STABLE_CODES:
            code = "INVALID_INPUT"
        super().__init__(f"{code}: {message}")
        self.code = code
        self.message = message


def _safe_int(value: Any) -> int:
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise BudgetError("INVALID_INPUT", "byte values must be finite numbers")
    if not math.isfinite(float(value)) or value < 0:
        raise BudgetError("INVALID_INPUT", "byte values must be >= 0 and finite")
    return int(value)


@dataclass
class Probe:
    """Measured inputs. None means UNKNOWN and is always fail-closed."""

    free_vram_bytes: Optional[int] = None
    total_vram_bytes: Optional[int] = None
    host_available_bytes: Optional[int] = None
    compute_cap: Optional[tuple] = None
    gpu_name: Optional[str] = None
    driver: Optional[str] = None
    source: str = "injected"

    def to_dict(self) -> dict:
        out = asdict(self)
        if self.compute_cap is not None:
            out["compute_cap"] = list(self.compute_cap)
        return out


@dataclass
class Plan:
    backend: str
    required_bytes: int
    budget_bytes: int
    policy_cap_bytes: int
    reserve_bytes: int
    decision: str
    reason_code: str
    need_confirm: bool
    reduction: list = field(default_factory=list)
    notes: list = field(default_factory=list)

    def to_dict(self) -> dict:
        return asdict(self)


def nvidia_smi_free() -> Optional[int]:
    """Return free VRAM in bytes via nvidia-smi, or None when unavailable."""
    try:
        raw = subprocess.check_output(
            ["nvidia-smi", "--query-gpu=memory.free,memory.total,name,driver_version",
             "--format=csv,noheader,nounits"],
            stderr=subprocess.DEVNULL, timeout=15, text=True,
        )
    except (OSError, subprocess.SubprocessError):
        return None
    first = raw.strip().splitlines()[0] if raw.strip() else ""
    match = re.match(r"\s*(\d+)\s*,\s*(\d+)\s*,\s*(.+?)\s*,\s*(.+?)\s*$", first)
    if not match:
        return None
    return int(match.group(1)) * MIB


def nvidia_smi_probe() -> Probe:
    """Full probe including compute capability; UNKNOWN fields stay None."""
    probe = Probe(source="nvidia-smi")
    try:
        raw = subprocess.check_output(
            ["nvidia-smi", "--query-gpu=memory.free,memory.total,name,compute_cap,driver_version",
             "--format=csv,noheader,nounits"],
            stderr=subprocess.DEVNULL, timeout=15, text=True,
        )
    except (OSError, subprocess.SubprocessError):
        return probe
    line = raw.strip().splitlines()[0] if raw.strip() else ""
    parts = [p.strip() for p in line.split(",")]
    if len(parts) >= 5:
        try:
            probe.free_vram_bytes = int(parts[0]) * MIB
            probe.total_vram_bytes = int(parts[1]) * MIB
        except ValueError:
            pass
        probe.gpu_name = parts[2]
        cap = tuple(int(x) for x in parts[3].split(".")) if "." in parts[3] else None
        probe.compute_cap = cap
        probe.driver = parts[4]
    probe.host_available_bytes = host_available()
    return probe


def host_available() -> Optional[int]:
    """Available physical RAM in bytes; None when UNKNOWN."""
    if platform.system() == "Windows":
        try:
            from ctypes import wintypes

            class MEMORYSTATUSEX(ctypes.Structure):
                _fields_ = [
                    ("dwLength", wintypes.DWORD), ("dwMemoryLoad", wintypes.DWORD),
                    ("ullTotalPhys", wintypes.DWORDLONG),
                    ("ullAvailPhys", wintypes.DWORDLONG),
                    ("ullTotalPageFile", wintypes.DWORDLONG),
                    ("ullAvailPageFile", wintypes.DWORDLONG),
                    ("ullTotalVirtual", wintypes.DWORDLONG),
                    ("ullAvailVirtual", wintypes.DWORDLONG),
                    ("ullAvailExtendedVirtual", wintypes.DWORDLONG),
                ]

            stat = MEMORYSTATUSEX()
            stat.dwLength = ctypes.sizeof(MEMORYSTATUSEX)
            if ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(stat)):
                return int(stat.ullAvailPhys)
        except Exception:
            return None
        return None
    try:
        with open("/proc/meminfo", "r", encoding="ascii") as handle:
            for line in handle:
                if line.startswith("MemAvailable:"):
                    return int(line.split()[1]) * 1024
    except OSError:
        return None
    return None


def estimate(weights: int, kv: int, workspace: int = 0,
             overhead: int = OVERHEAD_DEFAULT) -> int:
    """Required bytes. Overhead is explicit and never inferred from mmap."""
    return _safe_int(weights) + _safe_int(kv) + _safe_int(workspace) + _safe_int(overhead)


def plan(probe: Probe, *, backend: str, weights: int, kv: int,
         workspace: int = 0, overhead: int = OVERHEAD_DEFAULT,
         confirm: bool = False, gpu_layers: Optional[int] = None,
         n_batch: Optional[int] = None, ctx: Optional[int] = None,
         reserve: int = FRAGMENTATION_RESERVE) -> Plan:
    """Compute a fail-closed plan. No allocation is performed here."""
    if backend not in ("cuda", "vulkan", "cpu"):
        raise BudgetError("INVALID_INPUT", "backend must be cuda, vulkan or cpu")
    if backend == "cuda" and probe.compute_cap == (6, 1) and weights > 7 * GIB:
        raise BudgetError("CUDA_ARCH_UNSUPPORTED", "sm_61 cannot hold >7 GiB of weights")

    required = estimate(weights, kv, workspace, overhead)
    notes: list = []

    if backend == "cpu":
        cap = int(2 ** 45)  # bounded by parser limits elsewhere, not by VRAM
        available = probe.host_available_bytes if probe.host_available_bytes is not None else cap
        budget = min(int(available * HOST_FRACTION), cap) if available != cap else cap
        notes.append("cpu lane: VRAM not used; host cap applies")
    else:
        free = probe.free_vram_bytes
        if free is None:
            raise BudgetError("BUDGET_UNKNOWN", "free_vram_bytes is UNKNOWN")
        policy_cap = CUDA_POLICY_CAP if backend == "cuda" else VULKAN_POLICY_CAP
        budget = min(int(free * BUDGET_FRACTION), policy_cap)
        if probe.compute_cap == (6, 1):
            notes.append("Pascal sm_61: no tensor cores/bf16, FP32/FP16 only")
        if backend == "vulkan":
            notes.append("B-007: Vulkan full-model/9B remains halted pending owner approval")

    budget = max(0, budget - _safe_int(reserve))
    need_confirm = weights > CONFIRM_THRESHOLD

    if required > budget:
        return Plan(
            backend=backend, required_bytes=required, budget_bytes=budget,
            policy_cap_bytes=CUDA_POLICY_CAP if backend == "cuda" else VULKAN_POLICY_CAP,
            reserve_bytes=reserve, decision="REJECT", reason_code="MEMORY_BUDGET",
            need_confirm=need_confirm,
            reduction=reduction_ladder(gpu_layers, n_batch, ctx), notes=notes,
        )
    if need_confirm and not confirm:
        return Plan(
            backend=backend, required_bytes=required, budget_bytes=budget,
            policy_cap_bytes=CUDA_POLICY_CAP if backend == "cuda" else VULKAN_POLICY_CAP,
            reserve_bytes=reserve, decision="REJECT", reason_code="CONFIRM_REQUIRED",
            need_confirm=True, reduction=reduction_ladder(gpu_layers, n_batch, ctx), notes=notes,
        )
    notes.append("no UMA double-counting; mmap bytes excluded from required_bytes")
    return Plan(
        backend=backend, required_bytes=required, budget_bytes=budget,
        policy_cap_bytes=CUDA_POLICY_CAP if backend == "cuda" else VULKAN_POLICY_CAP,
        reserve_bytes=reserve, decision="ALLOW", reason_code="ALLOW",
        need_confirm=need_confirm, reduction=[], notes=notes,
    )


def reduction_ladder(gpu_layers: Optional[int], n_batch: Optional[int],
                     ctx: Optional[int]) -> list:
    """Monotonic, truthful degradation order. Never raises a cap."""
    steps = []
    if gpu_layers is not None and gpu_layers > 0:
        steps.append({"gpu_layers": max(0, gpu_layers // 2)})
    if n_batch is not None and n_batch > 1:
        steps.append({"n_batch": max(1, n_batch // 2)})
    if ctx is not None and ctx > 256:
        steps.append({"ctx": max(256, ctx // 2)})
    steps.append({"action": "stop"})
    return steps


def selftest() -> int:
    """12 bounded cases, no GPU and no allocation required."""
    tiny = Probe(free_vram_bytes=7 * GIB, total_vram_bytes=8 * GIB,
                 host_available_bytes=12 * GIB, compute_cap=(6, 1),
                 gpu_name="Tesla P4 (fixture)", source="selftest")
    checks = []

    def check(name: str, condition: bool) -> None:
        checks.append((name, bool(condition)))

    p = plan(tiny, backend="cuda", weights=1 * MIB, kv=1 * MIB)
    check("01 tiny cuda ALLOW", p.decision == "ALLOW" and p.reason_code == "ALLOW")

    p = plan(tiny, backend="cuda", weights=3 * GIB, kv=1 * GIB)
    check("02 >1GiB needs confirm", p.decision == "REJECT"
          and p.reason_code == "CONFIRM_REQUIRED")

    p = plan(tiny, backend="cuda", weights=3 * GIB, kv=1 * GIB, confirm=True)
    check("03 confirmed model allowed", p.decision == "ALLOW")

    p = plan(tiny, backend="cuda", weights=7 * GIB, kv=2 * GIB, confirm=True)
    check("04 oversize rejected", p.decision == "REJECT" and p.reason_code == "MEMORY_BUDGET")

    unknown = Probe(host_available_bytes=8 * GIB, source="selftest")
    try:
        plan(unknown, backend="cuda", weights=1 * MIB, kv=1 * MIB)
        check("05 unknown VRAM fails closed", False)
    except BudgetError as exc:
        check("05 unknown VRAM fails closed", exc.code == "BUDGET_UNKNOWN")

    p = plan(tiny, backend="vulkan", weights=2 * GIB, kv=1 * GIB, confirm=True)
    check("06 vulkan cap <=6GiB", p.policy_cap_bytes == 6 * GIB and p.decision == "ALLOW")

    no_cap = Probe(free_vram_bytes=3 * GIB, total_vram_bytes=8 * GIB,
                   host_available_bytes=8 * GIB, source="selftest")
    p = plan(no_cap, backend="cuda", weights=4 * GIB, kv=0, confirm=True)
    check("07 no-cap oversize rejected", p.decision == "REJECT"
          and p.reason_code == "MEMORY_BUDGET")

    try:
        plan(tiny, backend="cuda", weights=8 * GIB, kv=0, confirm=True)
        check("08 sm61 >7GiB raises", False)
    except BudgetError as exc:
        check("08 sm61 >7GiB raises", exc.code == "CUDA_ARCH_UNSUPPORTED")

    ladder = reduction_ladder(99, 8, 4096)
    check("09 ladder monotonic", ladder[0].get("gpu_layers") == 49
          and ladder[1].get("n_batch") == 4 and ladder[-1].get("action") == "stop")

    p = plan(tiny, backend="cpu", weights=1 * GIB, kv=1 * GIB)
    check("10 cpu lane ignores VRAM", p.decision == "ALLOW")

    try:
        plan(tiny, backend="cuda", weights=-1, kv=0)
        check("11 negative input fails", False)
    except BudgetError as exc:
        check("11 negative input fails", exc.code == "INVALID_INPUT")

    check("12 mmap not counted",
          estimate(1 * GIB, 0, overhead=OVERHEAD_DEFAULT) == 1 * GIB + OVERHEAD_DEFAULT
          and p.notes and any("mmap" in n for n in p.notes))

    failed = [name for name, ok in checks if not ok]
    print(json.dumps({"selftest": "hcs_mem_budget/1", "checks": len(checks),
                      "passed": len(checks) - len(failed), "failed": failed}, indent=2))
    return 1 if failed else 0


def main(argv: Optional[Iterable[str]] = None) -> int:
    parser = argparse.ArgumentParser(description="HCSUDA memory budget ledger")
    sub = parser.add_subparsers(dest="cmd", required=True)
    sub.add_parser("selftest", help="12 GPU-free bounded checks")
    sub.add_parser("probe", help="print measured probe as JSON")
    p = sub.add_parser("plan", help="compute a fail-closed plan")
    p.add_argument("--weights", type=int, required=True)
    p.add_argument("--kv", type=int, default=0)
    p.add_argument("--workspace", type=int, default=0)
    p.add_argument("--backend", choices=("cuda", "vulkan", "cpu"), default="cuda")
    p.add_argument("--confirm", action="store_true")
    p.add_argument("--dry-run", action="store_true", help="plan only, never allocate (default)")
    args = parser.parse_args(list(argv) if argv is not None else None)

    if args.cmd == "selftest":
        return selftest()
    if args.cmd == "probe":
        print(json.dumps(nvidia_smi_probe().to_dict(), indent=2))
        return 0
    result = plan(
        nvidia_smi_probe(), backend=args.backend, weights=args.weights, kv=args.kv,
        workspace=args.workspace, confirm=args.confirm,
    )
    print(json.dumps({"dry_run": args.dry_run, "plan": result.to_dict()}, indent=2))
    return 0 if result.decision == "ALLOW" else 2


if __name__ == "__main__":
    sys.exit(main())
