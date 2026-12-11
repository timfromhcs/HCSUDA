# V30 Failures — precise blockers (2026-12-11T14:12Z)

| ID | Status | Details |
|---|---|---|
| NDK_MISSING | CLOSED | `D:\Android\Sdk\ndk\29.0.14206865` present |
| GRADLE_MISSING | CLOSED (not on path) | Build script is headless aapt2/javac/d8/apksigner; no Gradle needed — E-05 |
| JAVA_HOME_MISPIN | CLOSED | Build script sets JBR `25.0.4.1` explicitly — E-07 |
| MODEL_ASSET_MISSING | CLOSED | ONNX/AAR files present and hashed — E-05 |
| BOOTSTRAP_DIGEST_MISMATCH | OPEN | Manifest `32,979,540 B / 4a4cb1ac…` vs actual `23,092,115 B / 9285d3d7…`; quarantined |
| TERMUX_PATH_BOUND / WXM_EXEC_BLOCKED | OPEN (owner) | Official bootstrap compiled for `com.termux`; W^X blocks exec from `filesDir`. Option C is complete; A/B needs an owner licence/ADR — §15.2 |
| LICENCE_REVIEW_PENDING | OPEN | Termux repo `NOASSERTION`; proot/talloc GPL/LGPL — review before redistribution |
| PHANTOM_PROCESS_LIMIT | DOCUMENTED | No adb global settings change; limitation recorded, not claimed as fixed |
| TOOL_AUTH_GATE_MISSING | CLOSED (ADR-009) | All tools are read-only side-effect-free probes; approval would be dead UI. Gate required before the first side-effecting tool |
| BRAND_ASSETS_OWNER | CLOSED (assets) | Two owner-selectable SVG marks added; no brand self-declared |
| APK_DEBUG_SIGNING | OPEN | Debug-signed APK only; release signing needs owner keystore |
| B-007 | HALTED | No Vulkan full-model/9B run |
| R-03 / Q-NEW-01 | OPEN | Inherited research blockers |
| RELEASE_OWNER_CONFIRMATION_PENDING | PENDING | Push authorized; tag/push-to-main/GitHub release/cloud publish not performed |
