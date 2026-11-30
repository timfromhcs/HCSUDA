# HCSUDA Agent Skill & MCP Quick-Start

Use this guide when an autonomous coding/research agent needs to run GPU compute, local AI inference, HDD-to-RAM live quantization, CUDA source migration, or synthetic `autoresearch` via HCSUDA.

## 1. MCP Server (`hcsbridge-mcp`, stdio JSON-RPC 2.0)

Start `hcsbridge-mcp.exe` as an MCP stdio server. Available read-only discovery tools:
- `hcs_runtime_info` — active backend (`Vulkan` / `CPU`), version, C ABI.
- `hcs_list_devices` — enumerated GPUs + CPU fallback.
- `hcs_memory_budget` — live `VK_EXT_memory_budget` heap/budget/usage.
- `hcs_list_kernels` — 25 built-in compute kernels.
- `hcs_list_models` — safe HDD Model Vault catalog metadata.

## 2. Local REST API (`hcsbridge-rest`)

Bearer-token authenticated localhost API (`http://127.0.0.1:8712/api/v1/...`):
- `GET /api/v1/health`, `/api/v1/devices`, `/api/v1/memory/budget`, `/api/v1/models`
- `POST /api/v1/translate/scan` — scan `.cu` source for supported HCSUDA shapes.
- `GET /ui/` — HCSUDA V3 Control Center web console.

## 3. CLI Recipes (`hcsinfer`, `hcsport`, `hcsgguf`, `hcsdoctor`)

```powershell
# 1. Probe hardware, UMA memory budget & available AI backends
hcsinfer probe --json

# 2. Run local LLM inference on Vulkan
hcsinfer llm --model models\SmolLM2-135M-Q4_K_M.gguf --prompt "Hello" --max-tokens 32

# 3. Stream HDD model chunk into bounded RAM & live-quantize to Q4_0 / Q8_0
hcsinfer stream-quant --file models\Qwen3-1.7B-Q4_K_M.gguf --ram-mb 64 --chunk-kb 2048 --fmt q4_0

# 4. Karpathy-style synthetic autoresearch (random init -> ratchet loop)
hcsinfer autoresearch --trials 6 --steps 30

# 5. Inspect GGUF tensor table (J-Space / Weight Editor)
hcsgguf --tensors models\SmolLM2-135M-Q4_K_M.gguf

# 6. Scan & convert CUDA .cu source to HCSIR
hcsport --convert kernel.cu --output kernel.hcsir
```
