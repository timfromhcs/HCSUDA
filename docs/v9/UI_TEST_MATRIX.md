# HCSUDA V9 UI Test Matrix

| Surface | Route / Control | Verification Status | Notes |
|---|---|---|---|
| Dashboard (`ui_page.cpp`) | `/` · Device & Memory overview | `smoke-tested` | Reconciling V7/H7 branding -> V9 in V9-004. |
| REST API (`hcsbridge-rest`) | `/health`, `/version`, `/api/v1/*` | `verified` | Covered by `tests/api/test_rest_framing.py` & `check-openapi.ps1`. |
| MCP Server (`hcsbridge-mcp`) | `stdio` (`2025-11-25`) | `verified` | Covered by `tests/mcp/test_stdio.py` & `test_sdk.py`. |
