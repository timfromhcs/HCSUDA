# Vulkan shader and pipeline blockers — review findings

Created 2026-11-29 by the cloud agent as slice (2) of the division in
`docs/AGENT_COORDINATION.md`. Findings are from reading the code and the official Vulkan header,
not from assumptions. No Windows/Vulkan execution was possible in this environment; every runtime
statement below is marked accordingly.

## B1 — Device limits were never checked before requesting pipelines (fixed)

`kKernels`-driven `createDescriptorLayouts()` requests **8** storage buffers at bindings 0..7 and
`kMaxPushConstants = 128` bytes of push constants for every pipeline. Vulkan only *guarantees*
`maxPerStageDescriptorStorageBuffers >= 4`; a driver that reports 4–7 would fail at
`vkCreateDescriptorSetLayout`/pipeline creation with a hard error instead of being skipped.

The device report never looked at `maxPerStageDescriptorStorageBuffers`,
`maxDescriptorSetStorageBuffers`, `maxStorageBufferRange` or `maxPushConstantsSize`
(`grep` showed only `maxStorageBufferRange` being copied into caps).

Fix (this commit): `detectDevice` now gates the device on those documented limits, drops it from
the usable set with an explicit stderr reason, and `kStorageBindingCount` is a single constant used
by both the gate and the layout.

## B2 — Host-visible-only buffers on discrete GPUs (known, documented)

Every buffer is host-visible and coherent. On integrated UMA hardware (the reference 680M) this is
correct and fast; on discrete GPUs it is a slow path. Fixing it needs device-local memory plus
staging and is already listed as planned in `docs/KNOWN_LIMITATIONS.md`. Not changed here.

## B3 — Single descriptor set with 8 bindings, no images (known, documented)

No samplers, images, specialization constants or descriptor indexing. Every kernel therefore has
to fit its data into storage buffers. Consequence for new kernels: a kernel needing more than 8
storage buffers cannot be added without a layout change, and any such change must update
`kStorageBindingCount` and the device gate together.

## B4 — One command buffer and one fence per submission (known)

`kSubmissions`-style batching exists, but there is no workgroup-to-workgroup pipelining beyond the
four-stage scan. Correct, not fast. No claim is made otherwise.

## B5 — Missing in-repo validation for generated GLSL from HCSCC (verified present)

The build already lowers `tests/fixtures/ir/vecadd.hcsir` with `hcscc` and compiles the result with
`glslc` as a build dependency (`CMakeLists.txt`, `hcs_ir_shader_check`), now covering two fixtures (`vecadd`, `vecminmax`). That is a real, cheap
regression gate: a lowering bug breaks the build, not the user. Keep it; extend the fixture list
when new IR opcodes land.

## B6 — Shader source of truth

`shaders/hksl/*.comp` (25 files) are compiled at build time by `glslc --target-env=vulkan1.1 -O`
and embedded. `shaders/generated_spirv/` is not a source of truth. Any shader edit must keep the
build-time compile path green; there is no runtime shader compilation.

## Recommendations (ordered by value/risk)

1. Keep the new device-limit gate; add a test that a synthetic low-limit device is rejected once a
   device-enumeration seam exists.
2. Before adding kernels, check the 8-binding budget; reuse buffers instead of widening the layout.
3. Device-local + staging allocation is the single largest real performance gap for discrete GPUs.
4. **Addressed**: `tests/fixtures/ir/vecminmax.hcsir` (min/max/add) is now lowered and compiled by the build-time glslc gate (IR-25).

## Shader verification performed with real Vulkan tools

This environment has no GPU, but `glslc` and `spirv-val` are real Vulkan toolchain binaries, so the
compile+validate half of the pipeline was executed for every shader and the generated fixture:

| Check | Result |
|---|---|
| `glslc --target-env=vulkan1.1 -O` on all 25 `shaders/hksl/*.comp` | **25 OK, 0 failures** |
| `spirv-val` on every resulting SPIR-V module | **25 OK, 0 failures** |
| `hcscc` lowering of `tests/fixtures/ir/vecminmax.hcsir` | 1027 bytes GLSL, 8 instructions, 3 buffers |
| `glslc` + `spirv-val` on that generated GLSL | **valid** (1660-byte module) |

This means the build-time shader path is sound independent of any GPU, and the second IR fixture
reduces the risk of a lowering regression reaching users.

### Measured binding and push-constant usage

Across all 25 shaders the **highest binding index is 2** (three storage buffers); the descriptor set
layout nonetheless declares **8** bindings. The largest push-constant block is `gemm` with 96 bytes
against a 128-byte limit.

Consequence: `kStorageBindingCount = 8` is a request, not a requirement. Reducing it to the actual
maximum (3) would widen hardware compatibility from "8-per-stage" to the Vulkan-guaranteed 4 while
staying device-limit gated. It is **not** done here because every pipeline and every future kernel
depends on it and it must be validated on Windows with validation layers; it is recorded as the
cheapest real portability win.

## Verification status

* Source review and header limits: verified here.
* Runtime behaviour on a low-limit driver: **not verified** (no such driver available).
* Shader compile and SPIR-V validation: **verified** with real `glslc`/`spirv-val` binaries
  (25/25 shaders and the generated fixture).
* The reference Radeon 680M run remains the only real-hardware evidence in the repo.
