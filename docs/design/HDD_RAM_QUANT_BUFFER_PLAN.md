# HDD-to-RAM Streaming Buffer & Live Quantize/Dequantize Plan

> **Compliance:** Follows `AGENTS.md` §2.2 (UMA memory model) and §2.3 (HDD model storage policy). HDD is treated strictly as persistent storage; all RAM and Vulkan staging allocations are bounded by runtime memory budgets and host-available memory checks.

## 1. Architecture

```text
  [HDD / Model File (.gguf / raw)]
           │  Bounded chunked read (e.g., 1–16 MiB chunks, RAII file handle)
           ▼
  [HddRamRingBuffer (Bounded RAM)]
           │  Enforces max_ram_bytes <= min(user_cap, 50% hostAvailableMemory)
           │  Backpressure + eviction / release_chunk() on memory pressure
           ▼
  [Live Quantize / Dequantize Engine]
           ├── Dequantize: Q8_0 -> F32, Q4_0 -> F32, F16 -> F32
           ├── Quantize  : F32 -> Q8_0, F32 -> Q4_0, F32 -> F16
           └── Vulkan / CPU staging: uploads bounded F32/quantized tiles to hcsBuffer
```

## 2. Supported Formats & Memory Safety Invariants

1. **Q8_0 (32 weights/block, 34 bytes/block: IEEE-754 `uint16_t` fp16 scale + 32 × `int8_t`)**
   - Compression ratio: ~3.76× vs FP32.
   - Exact GGUF block layout compatibility (`block_q8_0`).
2. **Q4_0 (32 weights/block, 18 bytes/block: IEEE-754 `uint16_t` fp16 scale + 16 × `uint8_t` packed nibbles)**
   - Compression ratio: ~7.11× vs FP32.
   - Exact GGUF block layout compatibility (`block_q4_0`).
3. **F16 (`uint16_t` IEEE-754 half-precision) <-> F32 (`float`)**
   - Compression ratio: 2.0× vs FP32.
4. **Memory-Safety Guarantees**:
   - Integer overflow checks on every `count * block_bytes` and `offset + bytes` calculation.
   - Hard RAM cap (`ram_budget_bytes`) checked before every chunk allocation; fails closed with `HCS_E_OUT_OF_MEMORY` if exceeded, never triggering OS-wide OOM or swap thrashing.
   - Explicit `evictAll()` / `releaseChunk()` to drop staging memory under UMA pressure.
   - Bounds-checked nibble/block indexing (handles arbitrary element counts padded to block size 32).

## 3. Verification & Scaling Loop

1. **Unit & Property Tests (`test_hdd_ram_quant.cpp`)**:
   - `F32 <-> F16`, `F32 <-> Q8_0`, `F32 <-> Q4_0` round-trip SNR / max-error bounds.
   - Bounded RAM budget enforcement (rejects over-budget allocation cleanly).
   - Chunked HDD file streaming + live dequantize + live re-quantize on a real temporary file and on `models/SmolLM2-135M-Q4_K_M.gguf` header/payload slice.
2. **Small-to-Large Model Loop (`hcsinfer`)**:
   - Small: `SmolLM2-135M-Q4_K_M.gguf` & `SmolLM2-135M-BF16.gguf` (verify `llama-cli` Vulkan + `hcsinfer` stream-buffer).
   - Large: `Qwen3-1.7B-Q4_K_M.gguf` (verify bounded RAM/UMA budget stays within cap).
3. **Full Gates**:
   - `windows-tests`, `windows-cpu-only`, `windows-validation` (zero Vulkan validation errors).
