# V32 Failures — inherited and open

| ID | Status | Details |
|---|---|---|
| B-007 | HALTED | No Vulkan full-model/9B run without bounded memory plan and owner approval |
| R-03 | OPEN | cudaLaunchKernel parity not measured |
| WEIGHTS_NOT_AVAILABLE | OPEN | No weights on disk (Audit A) |
| CONSENT_NOT_APPROVED | OPEN | V32-002 must record owner approval rows before download/upload |
| STEP_SWEEP_INCOMPLETE | OPEN | No 64→32→16→8 sweep exists |
| TOOL_SCHEMA_VIOLATION | OPEN | DLM tool fixtures report executed_tools=0 |
| RAW_SHELL_BLOCKED | OPEN | No raw shell from model output allowed |
| LANG_ADHERENCE_FAIL | OPEN | No EN/DE DLM output contract |
| SSE_BUFFERED_NOT_STREAMED | OPEN | V31-008 inherited; no socket callback in REST |
| AUTHORIZATION_GATE_MISSING | OPEN | V31-009 inherited; no server-side side-effect gate |
| ANDROID_COPY_NOT_RESOURCED | OPEN | No strings.xml / res |
| ADAPTIVE_ICON_MISSING | OPEN | No launcher icon |
| INSTALLER_UI_MISSING | OPEN | Headless setup EXE only |
| SCREENSHOT_HASH_MISSING | OPEN | 74 screenshots, no gallery, only v27+3 v31 current |
| HF_PUBLISH_UNAUTHORIZED | PENDING | Owner consent given; repo row pending |
| APK_DEBUG_SIGNING | OPEN | Debug-signed only |
| LANG_ADHERENCE_FAIL | CLOSED | E-05: EN/DE adherence 1.0 on all four step counts after fixture/target repair |
| TOOL_SCHEMA_VIOLATION | CLOSED | E-05: tool_call_exact 1.0 on all step counts; canonical envelope validator PASS |
