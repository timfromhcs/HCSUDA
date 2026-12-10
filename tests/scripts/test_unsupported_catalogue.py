import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

matrix = (ROOT / "docs/compatibility/cuda-api-matrix.md").read_text(encoding="utf-8")
assert "Unsupported, permanent" in matrix, "CUBIN/SASS must stay unsupported"
assert "**Never**" in matrix, "system DLL spoofing must stay never"

compat = (ROOT / "include/hcsuda/hcsuda_cuda_compat.h").read_text(encoding="utf-8")
assert "cudaLaunchKernel" not in compat, "R-03 must stay a recorded blocker, not a fake symbol"

ptx_tests = (ROOT / "crates/hcsuda-ptx/tests/parity.rs").read_text(encoding="utf-8")
assert "integer_opcodes_are_rejected_not_emitted_as_f32" in ptx_tests, "integer f32 mis-emission must stay rejected"

ptx_cpp = (ROOT / "src/translation/ptx_experimental/ptx_import.cpp").read_text(encoding="utf-8")
assert "sm_61" in ptx_cpp, "sm_61 textual allowlist must remain present"
assert "sm_60" not in ptx_cpp, "sm_60 must remain outside the allowlist"

lowering = (ROOT / "src/ir/lower_glsl.cpp").read_text(encoding="utf-8")
assert re.search(r"barrier lowering requires uniform control-flow analysis \(not implemented\)", lowering), "barrier must stay fail-closed"

catalogue = (ROOT / "docs/v28/UNSUPPORTED_CATALOGUE.md").read_text(encoding="utf-8")
for token in ("CUBIN / SASS execution", "cudaLaunchKernel", "Full-model Vulkan / 9B load", "Pretrained DLM training"):
    assert token in catalogue, f"missing catalogue row: {token}"

print("UNSUPPORTED_CATALOGUE_TEST_PASS")
