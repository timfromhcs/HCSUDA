# V31 Failures — inherited and open

| ID | Status | Details |
|---|---|---|
| B-007 | HALTED | No Vulkan full-model/9B run without bounded memory plan and owner approval |
| R-03 | OPEN | Real cudaLaunchKernel parity not measured |
| Q-NEW-01 | OPEN | Inherited research question |
| WEIGHTS_NOT_AVAILABLE | OPEN | `models/Qwen3.5-0.8B-Base` and `D:\HCSModels` absent (Audit A) |
| CONSENT_NOT_APPROVED | OPEN | No V31 asset row approved yet; no download permitted |
| SSE_BUFFERED_NOT_STREAMED | OPEN | `rest_server.cpp:504-512` Content-Length; no chunked flush (Audit B) |
| AUTHORIZATION_GATE_MISSING | OPEN | No side-effecting tool gate; ADR-009 trigger |
| SKILL_VALIDATOR_NOT_IN_CI | OPEN | `check_skills_registry.py` outside CTest/CI |
| MCP_TOOLS_STATIC | OPEN | Studio static 12-tool table (`app.js:735-748`) |
| ANDROID_COPY_NOT_RESOURCED | OPEN | No `strings.xml`, no `res/`, no launcher icon |
| ADAPTIVE_ICON_MISSING | OPEN | Manifest has no `android:icon` |
| RESEARCH_SOURCE_UNREACHABLE | PENDING | To be measured in V31-001 |
| PROOF_STATUS_UNVERIFIED | OPEN | Research ledgers not written |
| RELEASE_OWNER_CONFIRMATION_PENDING | OPEN | No push/tag/release/cloud in autonomous execution |
| APK_DEBUG_SIGNING | OPEN | Debug-signed only |
