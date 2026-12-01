# HCSUDA V9 UI Test Matrix

| Surface | Route / Control | Verification Status | Notes |
|---|---|---|---|
| Dashboard (`ui_page.cpp`) | `/` · Device & Memory overview | `verified` (CTest `hcs_ui_capture`) | Reconciled V7/H7 branding -> `HCSUDA Studio` / `HCS` (`1770a45`). |
| REST API (`hcsbridge-rest`) | `/health`, `/version`, `/api/v1/*` | `verified` | `test_rest_framing.py` (`REST_HTTP_FRAMING_PASS`, `MCP_HTTP_LOOPBACK_PASS`, `REST_TRANSLATION_JOBS_PASS`) & `check-openapi.ps1` (`21 paths`). |
| MCP Server (`hcsbridge-mcp`) | `stdio` (`2025-11-25`) | `verified` | `test_stdio.py` & `test_sdk.py` (`MCP_SDK_SMOKE_PASS sdk=1.27.2`). |
