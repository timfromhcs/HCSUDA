# V1 scope decisions (release candidate)

The build contract allows reducing declared scope when a feature cannot be completed safely or
verified. These decisions are explicit so that no README or UI claim exceeds the code.

## In V1 (implemented and tested)

* C ABI v1: init/shutdown, device enumeration, caps, memory budget, buffers, flows, events,
  graphs, kernels, dispatch, structured errors.
* CPU backend (scalar + runtime AVX2/FMA) and Vulkan backend (dynamic loader, capability probing,
  host-visible buffers, compute pipelines, async flows with fence fallback).
* Built-in kernels: vecadd, scale, reduce-sum, chunked scan, transpose, FP32 matmul, 256-bin
  histogram, matadd, matsub, matscale, matvec and GEMM.
* HCSIR v1 verifier/interpreter (including `div`), HCSCC GLSL lowering, and GPU execution of
  generated SPIR-V via an experimental program API.
* Narrow CUDA source scan plus thirteen conformance-tested elementwise/scalar translation shapes
  with 1-D and row-major 2-D indexing; bounded read-only CUBIN/fatbin/PTX inspection. All other
  constructs fail closed.
* Model catalog with SHA-256, path allowlist and format inspection (storage only).
* Local-only REST API with token auth and a self-contained browser UI; MCP stdio server with
  seven read-only tools.
* Native single-file EXE installer with silent per-user install/uninstall.

## Explicitly out of V1 scope (not "coming soon" claims)

* **GGUF inference through llama.cpp.** No adapter is integrated and no weights are bundled; user-requested Apache-2.0 models are stored locally on D: (git-ignored), and no
  token-generation benchmark exists. The ModelVault stores and hashes files but reports every
  model as `runnable: false`. Any AI feature claim is removed from V1 copy.
* **Textual PTX importer.** An **experimental** scalar FP32 subset importer exists (PTX-01..04); generic PTX, CUBIN
  and SASS are unsupported; the exact version/target/opcode whitelist is published in the importer and PTX-01..04 tests.
* **Qt/WebView2 native desktop shell.** The V1 UI is a local browser page served by REST. No Qt
  license review or WebView2 COM host is required for V1.
* **Streamable HTTP MCP and remote API binding.** stdio MCP and 127.0.0.1 REST only.
* **Image transforms, timeline semaphores, device-local staging, multi-GPU, dynamic parallelism,
  CUDA library ABI compatibility.** A tested 256-bin histogram kernel is included (KC-11/12).
* **Full UI settings pages.** Dashboard, Devices, Memory and Compatibility exist; other
  navigation sections are not advertised as working.

## Release still requires (honest open items)

* Clean-VM install/upgrade test and optional code signing (no certificate configured).
* A manually approved GitHub Release/tag. Repository publication and secret scan are already
  done (`docs/release/publication.md`); only the release approval is outstanding.
* Any cross-vendor claim beyond the tested AMD Radeon 680M + CPU backend.

These are listed as open, not silently treated as passed. The current build is a tested
development/release-candidate runtime, not a fully certified product.
