# Web-backed binary migration boundaries (2026-11-29)

Sources checked (official/primary where possible):

* NVIDIA CUDA Programming Guide, "The CUDA platform": PTX is compiled into a cubin for a specific
  physical GPU; cubins target a specific SM version and are not portable to other architectures.
  <https://docs.nvidia.com/cuda/cuda-programming-guide/01-introduction/cuda-platform.html>
* NVIDIA cuda-binary-utilities: a CUDA binary (cubin) is an ELF-formatted file containing CUDA
  executable code sections; `nvdisasm`/`cuobjdump` dump SASS.
  <https://docs.nvidia.com/cuda/cuda-binary-utilities/index.html>
* NVIDIA nvFatbin: a fatbin stores multiple variants (cubins and PTX) of one source; NVIDIA blog
  notes `-arch=sm_90` emits both sm_90 SASS and PTX for later JIT.
  <https://docs.nvidia.com/cuda/nvfatbin/index.html>
  <https://developer.nvidia.com/blog/runtime-fatbin-creation-using-the-nvidia-cuda-toolkit-12-4-compiler>
* Vulkan subgroups guide / tutorials: subgroup sizes vary by implementation (commonly 32 or 64 on
  AMD, 32 on NVIDIA/Intel); `VK_EXT_subgroup_size_control` is optional and not universal.
  <https://docs.vulkan.org/guide/latest/subgroups.html>
  <https://www.khronos.org/blog/vulkan-subgroup-tutorial>
* Peer-reviewed overview of GPU binary compatibility: CUDA binaries compiled for NVIDIA cannot run
  on AMD/Intel GPUs due to incompatible ISAs.
  <https://arxiv.org/html/2506.15993v1>

## Consequences for HCSUDA (binding)

1. **CUBIN/SASS execution on Radeon stays Unsupported.** It is NVIDIA machine code for a specific
   SM generation. No HCSUDA release may claim otherwise, and no CUBIN is loaded or JITed.
2. **Fatbin work is metadata-only.** Reporting embedded CUBIN/PTX counts and ELF header fields is
   safe; extracting/decoding SASS is out of scope. The current inspector already caps counts and
   never executes.
3. **Textual PTX is the only migration-relevant payload**, but a generic importer remains
   Experimental/out of V1. Any future subset needs its own opcode whitelist and conformance tests.
4. **Subgroup code must stay capability-driven.** Never assume warp size 32; query subgroup size
   and provide workgroup fallbacks. HCSUDA already reports `subgroup_size` and does not hardcode it.
5. **No new cross-vendor claim** without real Intel/NVIDIA hardware runs (owner blocker A3).

## Next planned slices (endless loop backlog)

| # | Slice | Gate before claim |
|---|---|---|
| B1 | More ELF/fatbin header metadata (class, machine, sm target) | BIN-04, 119/119 tests |
| B2 | PTX-text opcode whitelist (implemented as an experimental scalar subset after this research) | PTX-01..04 + explicit unsupported list |
| B3 | Capability-tier diagnostic output for subgroup size | Existing VK tests, no hardcoding |
| B4 | Owner actions A1/A2/A3 | Real evidence or remain blocked |

Every slice must end with build → test → fix → commit → push → hosted CI. No slice may convert
"inspection" into "execution" or add a full-CUDA claim.
