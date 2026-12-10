# V27 SEO — live-verified (2026-12-10T19:55Z)

| Field | Before (19:15Z) | After | Verification command / result |
|---|---|---|---|
| description | long About sentence, >120 chars | `Local-first Vulkan/CPU compute runtime with HCSIR, CUDA-source migration, Studio cockpit and Android companion.` (111 chars) | `gh api repos/timfromhcs/HCSUDA --jq .description` → exact string |
| homepage | `https://webgpu-demo-eta.vercel.app` (stale) | `https://hcsuda-webgpu-demo.vercel.app` | `gh api repos/timfromhcs/HCSUDA --jq .homepage` → exact alias |
| topics | `[]` | 20 topics: vulkan, cpu, cuda, llama-cpp, local-ai, edge-ai, onnx, gguf, diffusion, agent, mcp, rust, cpp, windows, android, offline-ai, inference, self-healing, webgpu, developer-tools | `gh api repos/timfromhcs/HCSUDA --jq '.topics|length'` → `20` |
| social preview | no local image | `docs/assets/social-preview.png`, 1280×640, 145,855 bytes | `SEO_OWNER_ACTION`: upload in GitHub Settings → About → Social preview; no public REST endpoint was verified, so no upload PASS is claimed |
| README | 250 lines, no embedded shots | 361 lines, first-screen one-liner, three embedded annotated screenshots, proof index | line count + links in README |

Repository meta was changed with `gh api -X PATCH repos/timfromhcs/HCSUDA` and
`gh api -X PUT /repos/timfromhcs/HCSUDA/topics --input -`; the authenticated account is
`timfromhcs` with `repo` scope. The WebGPU demo and Studio now carry description/OG/favicon metadata
in their HTML heads. The social preview upload remains an owner action and is documented, not faked.

*Made with love by HCSMedia & timfromhcs.*
