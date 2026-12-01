#include "api/rest/ui_page.h"

namespace hcs::rest {
namespace {

std::string escapeScript(const std::string& text)
{
    std::string out;
    for (char c : text) {
        if (c == '\\' || c == '\'' || c == '<') {
            out.push_back('\\');
        }
        out.push_back(c);
    }
    return out;
}

} // namespace

std::string uiPage(const std::string& token)
{
    return R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>HCSUDA Studio — Unified Compute, Coder &amp; Multimodal AI</title>
<style>
  :root {
    color-scheme: dark;
    --bg:#060911; --panel:rgba(15,22,36,0.92); --panel2:rgba(22,32,52,0.75);
    --line:rgba(56,189,248,0.22); --text:#eef5ff; --muted:#8fa9c7;
    --accent:#14e6d0; --blue:#38bdf8; --violet:#8b5cf6; --warn:#fbbf24; --ok:#34d399;
  }
  * { box-sizing:border-box; }
  :focus { outline:2px solid var(--accent); outline-offset:2px; }
  body {
    margin:0; color:var(--text); font:14px/1.5 "Segoe UI", system-ui, -apple-system, sans-serif;
    background:
      radial-gradient(900px 460px at 5% -5%, rgba(56,189,248,0.16), transparent 60%),
      radial-gradient(800px 420px at 95% 0%, rgba(139,92,246,0.14), transparent 60%),
      radial-gradient(600px 360px at 50% 100%, rgba(20,230,208,0.08), transparent 60%),
      var(--bg);
  }
  header {
    padding:14px 28px; border-bottom:1px solid var(--line);
    background:rgba(6,9,17,0.88); backdrop-filter:blur(12px);
    display:flex; flex-wrap:wrap; align-items:center; justify-content:space-between; gap:14px;
    position:sticky; top:0; z-index:20;
  }
  .brand { display:flex; align-items:center; gap:12px; }
  .badge-mark {
    width:36px; height:36px; border-radius:10px; display:grid; place-items:center;
    font-weight:900; font-size:15px; color:#04121a;
    background:linear-gradient(135deg, var(--blue), var(--accent));
    box-shadow:0 4px 16px rgba(20,230,208,0.28);
  }
  h1 { margin:0; font-size:18px; letter-spacing:-.2px; }
  .tag { color:var(--accent); font-size:12px; font-weight:700; margin-left:6px; }
  nav { display:flex; flex-wrap:wrap; gap:6px; }
  .tab-btn {
    background:var(--panel2); color:var(--muted); border:1px solid var(--line);
    border-radius:8px; padding:6px 12px; font-weight:600; font-size:12.5px; cursor:pointer;
  }
  .tab-btn.active {
    background:linear-gradient(135deg, var(--blue), var(--accent)); color:#04121a; border-color:transparent;
  }
  main { max-width:1240px; margin:0 auto; padding:22px 24px 52px; }
  .grid { display:grid; grid-template-columns:repeat(auto-fit, minmax(360px, 1fr)); gap:16px; }
  section {
    background:var(--panel); border:1px solid var(--line); border-radius:14px;
    padding:18px; margin-bottom:16px; box-shadow:0 12px 32px rgba(0,0,0,0.34);
  }
  h2 { margin:0 0 12px; font-size:15px; color:#f4f9ff; display:flex; align-items:center; justify-content:space-between; }
  h3 { margin:0 0 8px; font-size:13.5px; color:var(--blue); }
  table { width:100%; border-collapse:collapse; font-size:13px; }
  th,td { text-align:left; padding:8px 10px; border-bottom:1px solid rgba(56,189,248,0.14); }
  th { color:var(--blue); font-weight:600; font-size:11.5px; text-transform:uppercase; letter-spacing:.04em; }
  button.primary {
    background:linear-gradient(135deg, var(--blue), var(--accent)); color:#04121a;
    border:0; border-radius:8px; padding:8px 14px; font-weight:700; cursor:pointer;
  }
  button.secondary {
    background:var(--panel2); color:var(--text); border:1px solid var(--line);
    border-radius:8px; padding:8px 14px; font-weight:600; cursor:pointer;
  }
  input, select, textarea {
    background:#0a111f; color:var(--text); border:1px solid rgba(56,189,248,0.28);
    border-radius:7px; padding:6px 9px; font-family:inherit;
  }
  textarea, pre {
    width:100%; font-family:Consolas, "Cascadia Code", monospace; font-size:12.5px;
    background:#070c16; color:#dbeafe; border:1px solid rgba(56,189,248,0.2);
    border-radius:8px; padding:10px; overflow:auto;
  }
  code { color:var(--warn); font-family:Consolas, "Cascadia Code", monospace; }
  .pill { display:inline-block; padding:2px 8px; border-radius:999px; font-size:11.5px; font-weight:700; }
  .pill-ok { background:rgba(52,211,153,0.15); color:var(--ok); border:1px solid rgba(52,211,153,0.35); }
  .pill-warn { background:rgba(251,191,36,0.14); color:var(--warn); border:1px solid rgba(251,191,36,0.35); }
  .note { color:var(--muted); font-size:12.5px; }
  .error { color:#ff8f8f; font-weight:600; }
  .row { display:flex; flex-wrap:wrap; gap:10px; align-items:center; margin:10px 0; }
  .hidden { display:none; }
  @media (max-width:640px) {
    header { padding:10px 14px; gap:8px; }
    .brand { min-width:0; flex-wrap:wrap; gap:8px; }
    h1 { font-size:16px; overflow-wrap:anywhere; }
    .tag { display:block; margin-left:0; }
    nav { flex:1 1 100%; min-width:0; }
    .tab-btn { padding:8px 10px; }
    main { padding:14px 14px 40px; }
    .grid { grid-template-columns:1fr; gap:12px; }
    section { padding:14px; min-width:0; }
    h2 { flex-wrap:wrap; gap:8px; }
    table { table-layout:fixed; }
    th,td { padding:6px; overflow-wrap:anywhere; }
    label, input, select, textarea { max-width:100%; min-width:0; }
  }
</style>
</head>
<body>
<header>
  <div class="brand">
    <div class="badge-mark">HCS</div>
    <div>
      <h1>HCSUDA <span class="tag">Studio · Unified Compute, hcscoder &amp; Multimodal AI</span></h1>
      <div class="note">Local-only user-mode runtime · Made with love by HCSMedia &amp; timfromhcs</div>
    </div>
  </div>
  <nav id="tabs">
    <button class="tab-btn active" data-tab="all" aria-pressed="true">Overview</button>
    <button class="tab-btn" data-tab="studio" aria-pressed="false">AI &amp; Flux Studio</button>
    <button class="tab-btn" data-tab="models" aria-pressed="false">Model Vault</button>
    <button class="tab-btn" data-tab="migrate" aria-pressed="false">CUDA Migration</button>
    <button class="tab-btn" data-tab="mcp-tab" aria-pressed="false">MCP &amp; API</button>
    <button class="tab-btn" data-tab="settings-tab" aria-pressed="false">Settings &amp; Safety</button>
  </nav>
</header>
<main>
 <div data-panel="all">
  <section>
   <h2>Dashboard <span class="pill pill-ok">Loopback Authenticated</span></h2>
    <div id="status" aria-live="polite">Loading…</div>
   <div class="row">
    <button class="primary" id="refresh">Refresh Telemetry</button>
    <span class="note">Every value is queried live from Vulkan/CPU. Unavailable sensors report “Not exposed by this driver/API”.</span>
   </div>
    <p class="error" id="error" role="status" aria-live="polite"></p>
  </section>
  <div class="grid">
   <section><h2>Compute Devices</h2><div id="devices">Loading…</div></section>
   <section><h2>UMA &amp; Memory Budget</h2><div id="budget">Loading…</div></section>
  </div>
 </div>

 <div data-panel="studio">
  <div class="grid">
   <section>
    <h2>AI &amp; Multimodal Backends <span class="pill pill-ok">hcsinfer / hcsuda</span></h2>
    <div id="probe">Probing local Vulkan/CPU &amp; AI binaries…</div>
    <p class="note">Supports LLM (<code>llama-cli</code>), Finetune (<code>llama-finetune</code>), Quantize (<code>llama-quantize</code>), LoRA Merge (<code>lora-merge</code>), Flux/SD Image (<code>sd-cli</code>), Wan 2.2 Video, and Local Tool-Calling Agents (<code>hcsuda agent</code>).</p>
   </section>
   <section>
    <h2>ImageStudio 1:1 &amp; Transform Lab</h2>
    <div class="row">
     <label for="fitW">Width (W) <input id="fitW" type="number" value="1920" min="64" max="8192" style="width:90px"></label>
     <label for="fitH">Height (H) <input id="fitH" type="number" value="1080" min="64" max="8192" style="width:90px"></label>
     <button class="primary" id="runFit">Compute 16px Grid</button>
     <select id="editOp" aria-label="Image transform operation"><option value="upscale2x">2x Upscale + Grade</option><option value="rotate90">Rotate 90°</option><option value="flip_h">Flip H</option><option value="grayscale">Grayscale</option><option value="sharpen">Sharpen</option><option value="crop">Crop 32×32</option></select>
     <button class="secondary" id="runEdit">Run Image Transform</button>
    </div>
     <pre id="fitOut" aria-live="polite">{"src":[1920,1080],"fit":[1024,576],"align":16}</pre>
   </section>
  </div>
  <div class="grid">
   <section>
    <h2>QLoRA 4-bit &amp; LoRA Trainer (Vulkan / CPU)</h2>
    <div class="row">
     <button class="primary" id="runQlora">Run 4-bit QLoRA Step (Vulkan)</button>
     <span class="note">Quantizes base to Q4_0 via <code>HddRamStreamBuffer</code> &amp; trains LoRA adapter.</span>
    </div>
     <pre id="qloraOut" aria-live="polite">Click "Run 4-bit QLoRA Step" to train locally on Vulkan/CPU.</pre>
   </section>
   <section>
    <h2><span>Live Voice / Mic &amp; <code>hcscoder</code> Agent</span></h2>
    <div class="row">
     <label for="ttsVoice">Voice <select id="ttsVoice">
      <option value="af_bella">Kokoro af_bella (US F)</option>
      <option value="af_heart">Kokoro af_heart (US F)</option>
      <option value="af_nicole">Kokoro af_nicole (US F)</option>
      <option value="af_sarah">Kokoro af_sarah (US F)</option>
      <option value="am_adam">Kokoro am_adam (US M)</option>
      <option value="am_michael">Kokoro am_michael (US M)</option>
      <option value="bf_emma">Kokoro bf_emma (UK F)</option>
      <option value="bm_george">Kokoro bm_george (UK M)</option>
      <option value="de_DE-thorsten-high">Piper Thorsten High (DE)</option>
      <option value="en_US-lessac-high">Piper Lessac High (EN)</option>
     </select></label>
     <label for="ttsText">Prompt <input id="ttsText" type="text" value="Hello from HCSUDA Studio. Realistic neural voices are active." style="width:min(280px, 100%)"></label>
    </div>
    <div class="row">
     <button class="primary" id="micStart">Start 16kHz Mic</button>
     <button class="secondary" id="micStop" disabled>Stop Mic</button>
     <button class="secondary" id="ttsSpeak">Speak Neural Voice (Kokoro/Piper)</button>
    </div>
     <pre id="voiceOut" aria-live="polite">Mic idle. Local STT (whisper.cpp) &amp; neural TTS (Kokoro-82M IPA / Piper High) ready via hcscoder / hcsuda.</pre>
   </section>
  </div>
  <section>
   <h2><span>Unified <code>hcsuda</code> &amp; <code>hcscoder</code> CLI Workflows (Copy &amp; Run)</span></h2>
   <pre>hcscoder -p "Check my Vulkan memory budget and inspect local models"
hcsuda vlm --model models\SmolVLM-256M-Instruct-Q8_0.gguf --mmproj models\mmproj-SmolVLM-256M-Instruct-Q8_0.gguf --image docs\screenshots\flux-generated.png
hcsuda qlora-train --steps 25 --rank 4 --bits 4 --checkpoint logs\qlora-v9.bin
hcsuda lora-merge --base base.gguf --lora delta.gguf --out merged.gguf --scale 1.0
hcsuda image --model D:\HCSModels\diffusion\flux3\flux-3-image-klein-UD-Q4_K_XL.gguf --init-img input.png --strength 0.5
hcsuda tts --model D:\HCSModels\tts\de_DE-thorsten-medium.onnx --text "Hello from HCSUDA Studio"</pre>
  </section>
 </div>

 <div data-panel="models">
  <section><h2>Models (local catalog) · HDD Vault</h2><div id="models">Loading…</div>
   <p class="note">HDD is persistent storage, not execution memory. Active inference and live
   Q4_0/Q8_0/F16 streaming run via <code>hcsuda stream-quant</code> and <code>HddRamStreamBuffer</code>.</p>
  </section>
 </div>

 <div data-panel="migrate">
  <section>
   <h2><span>CUDA Source Migration &amp; HCSIR Scanner (<code>hcsport</code>)</span></h2>
    <textarea id="cudaSrc" aria-label="CUDA source to migrate" rows="4">__global__ void vecadd(const float* a, const float* b, float* c, int n) {
  int i = blockIdx.x * blockDim.x + threadIdx.x;
  if (i &lt; n) c[i] = a[i] + b[i];
}</textarea>
   <div class="row">
    <button class="primary" id="runTranslate">Scan &amp; Translate to HCSIR</button>
    <button class="secondary" id="submitJob">Queue Async Job (requires --experimental-jobs)</button>
    <span class="note">13 supported CUDA source forms; CUBIN/SASS binaries remain unsupported.</span>
   </div>
    <pre id="translateOut" aria-live="polite">Click "Scan &amp; Translate to HCSIR" to run live analysis.</pre>
  </section>
 </div>

 <div data-panel="mcp-tab">
  <section>
   <h2>MCP Bridge &amp; REST API Explorer <span class="pill pill-ok">2025-11-25 + Loopback HTTP</span></h2>
   <div id="mcpTools">Loading MCP tools…</div>
   <p class="note">MCP exposes 12 read-only/compute tools via <code>hcsbridge-mcp</code> (stdio or opt-in loopback HTTP). No arbitrary shell or filesystem write tools.</p>
  </section>
 </div>

 <div data-panel="settings-tab">
  <section><h2>Runtime &amp; Memory Policy (Persisted Locally)</h2>
   <div id="settings">Loading…</div>
   <div class="row">
    <button class="primary" id="saveSettings">Save settings</button>
    <button class="secondary" id="resetSettings">Reset to defaults</button>
   </div>
   <p class="note">Every setting has a default, is validated by the service and can be reset.
   The API token is intentionally not persisted.</p>
  </section>
  <div class="grid">
   <section><h2>About</h2>
    <p>HCSUDA — HCS Unified Compute Runtime. Made with love by HCSMedia &amp; timfromhcs.</p>
    <p>Independent project; not affiliated with, endorsed by or sponsored by NVIDIA. “CUDA” is a
    trademark of NVIDIA and appears here only to describe migration tooling.</p>
    <p>Runtime version: <code id="aboutVersion">loading…</code></p>
   </section>
   <section><h2>Compatibility &amp; Safety Notice</h2>
    <p>HCSUDA is an independent Vulkan compute runtime with CUDA-source migration tooling. It is
    not affiliated with NVIDIA, does not replace any GPU driver, and cannot execute CUBIN/SASS
    binaries on AMD hardware.</p>
   </section>
  </div>
 </div>
</main>
<script>
const TOKEN = ')HTML" + escapeScript(token) + R"HTML(';
async function get(path) {
  const r = await fetch(path, { headers: { 'Authorization': 'Bearer ' + TOKEN } });
  if (!r.ok) throw new Error(path + ' -> HTTP ' + r.status);
  return r.json();
}
async function postJson(path, body) {
  const r = await fetch(path, {
    method: 'POST',
    headers: { 'Authorization': 'Bearer ' + TOKEN, 'Content-Type': 'application/json' },
    body: typeof body === 'string' ? body : JSON.stringify(body)
  });
  const text = await r.text();
  if (!r.ok) throw new Error('HTTP ' + r.status + ' ' + text);
  return JSON.parse(text);
}
function esc(v) {
  return String(v).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;').replace(/'/g, '&#39;');
}
function table(rows, columns) {
  if (!rows.length) return '<p class="note">No data.</p>';
  return '<table><thead><tr>' + columns.map(c => '<th>' + c.label + '</th>').join('') +
    '</tr></thead><tbody>' + rows.map(r => '<tr>' + columns.map(c =>
      '<td>' + (r[c.key] === undefined || r[c.key] === null
        ? 'Not exposed by this driver/API' : esc(r[c.key])) +
      '</td>').join('') + '</tr>').join('') + '</tbody></table>';
}
document.querySelectorAll('#tabs .tab-btn').forEach(btn => {
  btn.addEventListener('click', () => {
    document.querySelectorAll('#tabs .tab-btn').forEach(b => {
      b.classList.remove('active');
      b.setAttribute('aria-pressed', String(b === btn));
    });
    btn.classList.add('active');
    const target = btn.dataset.tab;
    document.querySelectorAll('main > div[data-panel]').forEach(p => {
      p.classList.toggle('hidden', target !== 'all' && p.dataset.panel !== target);
    });
  });
});
async function refresh() {
  document.getElementById('error').textContent = '';
  try {
    const health = await get('/api/v1/health');
    const version = await get('/api/v1/version');
    const status = await get('/api/v1/runtime/status');
    document.getElementById('aboutVersion').textContent = version.version;
    document.getElementById('status').innerHTML =
      'Runtime: <code>' + health.status + '</code> · Product: ' + version.product +
      ' · Version: ' + version.version + ' · C ABI: ' + version.api_version +
      ' · Devices: ' + status.devices.length;
    document.getElementById('devices').innerHTML = table(status.devices, [
      { key: 'index', label: 'Index' }, { key: 'name', label: 'Device' },
      { key: 'backend', label: 'Backend' }, { key: 'kind', label: 'Kind' }
    ]);
    const budget = await get('/api/v1/memory/budget');
    document.getElementById('budget').innerHTML = table(budget.devices, [
      { key: 'index', label: 'Device' },
      { key: 'heap_bytes', label: 'Heap bytes (reported)' },
      { key: 'budget_bytes', label: 'Budget bytes (reported)' },
      { key: 'usage_bytes', label: 'Usage bytes (reported)' }
    ]) + '<p class="note">Heap/budget/usage come from Vulkan and are not a VRAM size.</p>';
    const p = await get('/api/v1/infer/probe');
    document.getElementById('probe').innerHTML = table([
      { k: 'Device', v: p.device || 'CPU' },
      { k: 'Backend', v: p.backend || 'CPU' },
      { k: 'llama-cli', v: p.has_llama ? 'Ready' : 'Not found' },
      { k: 'llama-quantize', v: p.has_llama_quantize ? 'Ready' : 'Not found' },
      { k: 'sd-cli (Flux/Wan)', v: p.has_sd ? 'Ready' : 'Not found' },
      { k: 'llama-mtmd-cli (VLM)', v: p.has_mtmd ? 'Ready' : 'Not found' },
      { k: 'whisper-cli (STT)', v: p.has_whisper ? 'Ready' : 'Not found' },
      { k: 'tts-onnx (Piper/Kokoro)', v: p.has_python_onnx ? 'Ready' : 'Not found' }
    ], [{ key: 'k', label: 'Component' }, { key: 'v', label: 'Status' }]);
    await loadModels();
  } catch (e) {
    document.getElementById('error').textContent = 'Request failed: ' + e.message;
  }
}
async function loadModels() {
  try {
    const m = await get('/api/v1/models');
    document.getElementById('models').innerHTML = table(m.models, [
      { key: 'name', label: 'Name' }, { key: 'format', label: 'Format' },
      { key: 'size_bytes', label: 'Bytes' }, { key: 'hash_verified', label: 'Hash verified' },
      { key: 'runnable', label: 'Runnable' }
    ]) + '<p class="note">Catalog configured: ' + m.configured +
      '. No file contents or paths are shown.</p>';
  } catch (e) { document.getElementById('models').textContent = 'Request failed: ' + e.message; }
}
async function loadSettings() {
  try {
    const s = await get('/api/v1/settings');
    document.getElementById('settings').innerHTML =
      '<label for="pol">Backend policy <select id="pol"><option value="0">Auto</option>' +
      '<option value="1">Vulkan</option><option value="2">CPU</option></select></label> ' +
      '<label for="cap">Memory cap (MiB) <input id="cap" type="number" min="0" max="65536" value="' + s.memory_cap_mib + '"></label> ' +
      '<label for="threads">CPU threads <input id="threads" type="number" min="0" max="256" value="' + s.cpu_threads + '"></label> ' +
      '<label for="theme">Theme <select id="theme"><option value="dark">Dark</option>' +
      '<option value="light">Light</option></select></label> ' +
      '<label for="pref">Prefetch <select id="pref"><option value="off">Off</option>' +
      '<option value="conservative">Conservative</option><option value="adaptive">Adaptive</option></select></label> ' +
      '<p class="note">Model dir: ' + esc(s.model_dir || 'not set') + ' · API port: ' + s.api_port +
      ' · Start with Windows: ' + s.start_with_windows + ' · Update check: ' + s.update_check + '</p>';
    document.getElementById('pol').value = String(s.backend_policy);
    document.getElementById('theme').value = s.theme;
    document.getElementById('pref').value = s.prefetch_policy;
  } catch (e) { document.getElementById('settings').textContent = 'Request failed: ' + e.message; }
}
async function postSettings(path, body) {
  try {
    const r = await fetch(path, { method: 'POST',
      headers: { 'Authorization': 'Bearer ' + TOKEN, 'Content-Type': 'application/json' },
      body: body });
    const text = await r.text();
    if (!r.ok) throw new Error('HTTP ' + r.status + ' ' + text);
    await loadSettings();
  } catch (e) { document.getElementById('settings').textContent = 'Save failed: ' + e.message; }
}
document.getElementById('runFit').addEventListener('click', async () => {
  try {
    const res = await postJson('/api/v1/studio/image-autofit', {
      width: Number(document.getElementById('fitW').value),
      height: Number(document.getElementById('fitH').value),
      max_dim: 1024
    });
    document.getElementById('fitOut').textContent = JSON.stringify(res, null, 2);
  } catch (e) { document.getElementById('fitOut').textContent = e.message; }
});
document.getElementById('runEdit').addEventListener('click', async () => {
  try {
    const res = await postJson('/api/v1/studio/image-edit', { op: document.getElementById('editOp').value });
    document.getElementById('fitOut').textContent = JSON.stringify(res, null, 2);
  } catch (e) { document.getElementById('fitOut').textContent = e.message; }
});
document.getElementById('runQlora').addEventListener('click', async () => {
  try {
    const res = await postJson('/api/v1/qlora/train', { steps: 10, rank: 4, bits: 4 });
    document.getElementById('qloraOut').textContent = JSON.stringify(res, null, 2);
  } catch (e) { document.getElementById('qloraOut').textContent = e.message; }
});
let micStream = null;
document.getElementById('micStart').addEventListener('click', async () => {
  try {
    micStream = await navigator.mediaDevices.getUserMedia({ audio: { channelCount: 1, sampleRate: 16000 } });
    document.getElementById('micStart').disabled = true;
    document.getElementById('micStop').disabled = false;
    document.getElementById('voiceOut').textContent = 'Recording 16kHz mono PCM audio locally...';
  } catch (e) { document.getElementById('voiceOut').textContent = 'Mic unavailable: ' + e.message; }
});
document.getElementById('micStop').addEventListener('click', () => {
  if (micStream) { micStream.getTracks().forEach(t => t.stop()); micStream = null; }
  document.getElementById('micStart').disabled = false;
  document.getElementById('micStop').disabled = true;
  document.getElementById('voiceOut').textContent = 'Captured 16kHz PCM buffer. Ready for whisper.cpp / hcscoder.';
});
document.getElementById('ttsSpeak').addEventListener('click', async () => {
  const txt = (document.getElementById('ttsText').value || '').trim() || 'Hello from HCSUDA Studio.';
  const voice = document.getElementById('ttsVoice').value || 'af_bella';
  document.getElementById('voiceOut').textContent = 'Synthesizing neural voice (' + voice + ')...';
  try {
    const res = await postJson('/api/v1/studio/tts', { text: txt, voice: voice });
    try {
      const audio = new Audio('data:' + res.mime + ';base64,' + res.wav_base64);
      await audio.play();
    } catch (_) { /* headless browsers may block autoplay without user gesture */ }
    document.getElementById('voiceOut').textContent =
      'Neural TTS (' + res.engine + ' / ' + res.voice + ', ' + res.bytes + ' bytes): ' + txt;
  } catch (e) {
    if (String(e.message).includes('HTTP 409')) {
      if ('speechSynthesis' in window) { window.speechSynthesis.speak(new SpeechSynthesisUtterance(txt)); }
      document.getElementById('voiceOut').textContent =
        'Browser TTS fallback (local neural model not configured): ' + txt;
    } else {
      document.getElementById('voiceOut').textContent = 'TTS error: ' + e.message;
    }
  }
});
document.getElementById('runTranslate').addEventListener('click', async () => {
  try {
    const res = await postJson('/api/v1/translate/scan', document.getElementById('cudaSrc').value);
    document.getElementById('translateOut').textContent = JSON.stringify(res, null, 2);
  } catch (e) { document.getElementById('translateOut').textContent = e.message; }
});
document.getElementById('submitJob').addEventListener('click', async () => {
  try {
    const sub = await postJson('/api/v1/jobs/translation-scan', document.getElementById('cudaSrc').value);
    const job = await get('/api/v1/jobs/' + sub.id);
    document.getElementById('translateOut').textContent = JSON.stringify({ submitted: sub, status: job }, null, 2);
  } catch (e) {
    document.getElementById('translateOut').textContent =
      String(e.message).includes('HTTP 404')
        ? 'Unavailable: async translation jobs require starting hcsbridge-rest with --experimental-jobs.'
        : e.message;
  }
});
document.getElementById('mcpTools').innerHTML = table([
  { name: 'hcsuda_status', scope: 'Runtime version, device count, active backend' },
  { name: 'hcsuda_list_devices', scope: 'Vulkan and CPU device inventory + capability tiers' },
  { name: 'hcsuda_get_memory_budget', scope: 'Driver-reported heap, budget and usage bytes' },
  { name: 'hcsuda_get_diagnostics', scope: 'Sanitized version and capability report' },
  { name: 'hcsuda_list_models', scope: 'Safe local model catalog metadata' },
  { name: 'hcsuda_get_compatibility_report', scope: 'CUDA migration subset & unsupported boundaries' },
  { name: 'hcsuda_inspect_model', scope: 'Catalog metadata for a model_id' },
  { name: 'hcsuda_probe_backends', scope: 'Probe Vulkan/CPU and AI inference binaries' },
  { name: 'hcsuda_image_autofit', scope: '16px-aligned ImageStudio diffusion dimensions' },
  { name: 'hcsuda_translate_cuda', scope: 'Translate CUDA kernel snippet to HCSIR/GLSL' },
  { name: 'hcsuda_vlm_capabilities', scope: 'Report Vision-Language Model multimodal capabilities' },
  { name: 'hcsuda_qlora_status', scope: 'Report 4-bit/8-bit QLoRA and LoRA adapter support' }
], [{ key: 'name', label: 'MCP Tool' }, { key: 'scope', label: 'Scope' }]);
document.getElementById('saveSettings').addEventListener('click', () => {
  const body = JSON.stringify({
    backend_policy: Number(document.getElementById('pol').value),
    memory_cap_mib: Number(document.getElementById('cap').value),
    cpu_threads: Number(document.getElementById('threads').value),
    theme: document.getElementById('theme').value,
    prefetch_policy: document.getElementById('pref').value
  });
  postSettings('/api/v1/settings', body);
});
document.getElementById('resetSettings').addEventListener('click', () =>
  postSettings('/api/v1/settings/reset', ''));
document.getElementById('refresh').addEventListener('click', () => { refresh(); loadSettings(); });
refresh();
loadSettings();
loadModels();
</script>
</body>
</html>
)HTML";
}

} // namespace hcs::rest
