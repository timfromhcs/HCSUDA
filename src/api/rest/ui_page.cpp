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
<title>HCSUDA V3 — Control Center</title>
<style>
  :root {
    color-scheme: dark;
    --bg:#080c14; --panel:rgba(18,26,40,0.88); --line:rgba(56,189,248,0.22);
    --text:#eaf2ff; --muted:#92acc8; --accent:#20d7c8; --blue:#38bdf8; --warn:#fbbf24;
  }
  * { box-sizing:border-box; }
  body {
    margin:0; color:var(--text); font:14px/1.5 "Segoe UI", system-ui, sans-serif;
    background:
      radial-gradient(800px 420px at 8% -5%, rgba(56,189,248,0.14), transparent 60%),
      radial-gradient(700px 380px at 92% 0%, rgba(32,215,200,0.12), transparent 60%),
      var(--bg);
  }
  header {
    padding:16px 28px; border-bottom:1px solid var(--line);
    background:rgba(8,12,20,0.85); backdrop-filter:blur(10px);
    display:flex; flex-wrap:wrap; align-items:center; justify-content:space-between; gap:12px;
  }
  .brand { display:flex; align-items:center; gap:12px; }
  .badge-mark {
    width:32px; height:32px; border-radius:8px; display:grid; place-items:center;
    font-weight:900; color:#04121a; background:linear-gradient(135deg, var(--blue), var(--accent));
  }
  h1 { margin:0; font-size:19px; letter-spacing:-.2px; }
  .tag { color:var(--accent); font-size:12px; font-weight:600; margin-left:6px; }
  main { max-width:1180px; margin:0 auto; padding:22px 24px 48px; }
  .grid { display:grid; grid-template-columns:repeat(auto-fit, minmax(360px, 1fr)); gap:16px; }
  section {
    background:var(--panel); border:1px solid var(--line); border-radius:14px;
    padding:18px; margin-bottom:16px; box-shadow:0 10px 28px rgba(0,0,0,0.28);
  }
  h2 { margin:0 0 12px; font-size:15px; color:#f4f9ff; display:flex; justify-content:space-between; }
  table { width:100%; border-collapse:collapse; font-size:13px; }
  th,td { text-align:left; padding:8px 10px; border-bottom:1px solid rgba(56,189,248,0.14); }
  th { color:var(--blue); font-weight:600; font-size:12px; text-transform:uppercase; letter-spacing:.03em; }
  button {
    background:linear-gradient(135deg, var(--blue), var(--accent)); color:#04121a;
    border:0; border-radius:8px; padding:8px 14px; font-weight:700; cursor:pointer;
  }
  input, select {
    background:#0c1422; color:var(--text); border:1px solid rgba(56,189,248,0.28);
    border-radius:6px; padding:5px 8px;
  }
  code { color:var(--warn); }
  .note { color:var(--muted); font-size:12.5px; }
  .error { color:#ff8f8f; }
</style>
</head>
<body>
<header>
  <div class="brand">
    <div class="badge-mark">H3</div>
    <div>
      <h1>HCSUDA <span class="tag">Control Center · Unified Compute &amp; AI</span></h1>
      <div class="note">Local-only user-mode runtime console · Made with love by HCSMedia &amp; timfromhcs</div>
    </div>
  </div>
  <div class="note">Vulkan 1.4 · CPU AVX2/FMA · HDD-RAM Quant Buffer · J-Space &amp; GGUF Studio</div>
</header>
<main>
 <section>
  <h2>Dashboard</h2>
  <div id="status">Loading…</div>
  <p><button id="refresh">Refresh Telemetry</button></p>
  <p class="note">Every value below is queried from the running runtime. Unavailable metrics are
  shown as “Not exposed by this driver/API” — no invented GPU utilization or temperature.</p>
  <p class="error" id="error"></p>
 </section>
 <div class="grid">
  <section><h2>Compute Devices</h2><div id="devices">Loading…</div></section>
  <section><h2>UMA &amp; Memory Budget</h2><div id="budget">Loading…</div></section>
 </div>
 <section><h2>Models (local catalog) · HDD Vault</h2><div id="models">Loading…</div>
  <p class="note">HDD is persistent storage, not execution memory. Active inference and live
  Q4_0/Q8_0/F16 streaming run via <code>hcsinfer</code> and <code>HddRamStreamBuffer</code>.</p>
 </section>
 <section><h2>Runtime &amp; Memory Policy (Persisted Locally)</h2>
  <div id="settings">Loading…</div>
  <p><button id="saveSettings">Save settings</button> <button id="resetSettings">Reset to defaults</button></p>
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
</main>
<script>
const TOKEN = ')HTML" + escapeScript(token) + R"HTML(';
async function get(path) {
  const r = await fetch(path, { headers: { 'Authorization': 'Bearer ' + TOKEN } });
  if (!r.ok) throw new Error(path + ' -> HTTP ' + r.status);
  return r.json();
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
    const devices = status.devices;
    document.getElementById('devices').innerHTML = table(devices, [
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
      '<label>Backend policy <select id="pol"><option value="0">Auto</option>' +
      '<option value="1">Vulkan</option><option value="2">CPU</option></select></label> ' +
      'Memory cap (MiB) <input id="cap" type="number" min="0" max="65536" value="' + s.memory_cap_mib + '"> ' +
      'CPU threads <input id="threads" type="number" min="0" max="256" value="' + s.cpu_threads + '"> ' +
      'Theme <select id="theme"><option value="dark">Dark</option>' +
      '<option value="light">Light</option></select> ' +
      'Prefetch <select id="pref"><option value="off">Off</option>' +
      '<option value="conservative">Conservative</option><option value="adaptive">Adaptive</option></select> ' +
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
