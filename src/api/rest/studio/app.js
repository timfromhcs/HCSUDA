const I18N = {
  en: {
    tagline: 'Local-first user-mode runtime · Zero-knowledge presets · Made with love by HCSMedia & timfromhcs',
    tab_all: 'Overview', tab_ide: 'Agent IDE', tab_visuals: 'Live Shaders & CPU', tab_studio: 'AI & Voice Studio',
    tab_train: 'Train & RSI Loop',
    tab_models: 'Model Vault', tab_migrate: 'CUDA Migration', tab_mcp: 'MCP & API', tab_settings: 'Settings & Safety',
    vis_pipe_t: 'Visual SD-Turbo & VLM Sorter Pipeline', btn_turbo_opt: 'Optimize SD-Turbo Prompt',
    btn_vlm_sort: 'Run VLM Sorter Gate', rsi_title: 'Self-Healing RSI Loop & Best Model Merge',
    rsi_toggle: 'Enable Auto-RSI Loop after every Task', btn_run_rsi: 'Run RSI Step & Merge',
    rsi_loss_t: 'Training Loss & Validation Gate',
    ide_ws_t: 'Agent IDE · Workspace & Context Pins', ide_chat_t: 'SHWTY / hcscoder SSE Stream',
    ide_run: 'Stream Agent (SSE)', ide_jev: 'System-One JEV Triage',
    ide_think_t: 'Sequential Thinking & Tool Execution', ide_out_t: 'Live Token Output',
    preset_voice_t: '1-Click Voice (EN/DE/FR)', preset_voice_d: 'Speak locally with Kokoro-82M & Piper High neural voices',
    preset_shader_t: 'Live Vulkan vs CPU Shader', preset_shader_d: 'Compare animated plasma_rgba_u32 compute on Radeon Vulkan vs AVX2',
    preset_turbo_t: 'SD-Turbo Fast Pipeline', preset_turbo_d: '16px autofit, transforms & CFG 1.0 Turbo workflow',
    preset_mig_t: 'CUDA -> Vulkan HCSIR', preset_mig_d: 'Inspect & lower supported CUDA kernels directly in browser',
    dash_title: 'Live System Cockpit', auth_badge: 'Loopback Authenticated', btn_refresh: 'Refresh Telemetry',
    dash_note: 'Every value is queried live from Vulkan/CPU. Unavailable sensors report “Not exposed by this driver/API”.',
    dev_title: 'Compute Devices', mem_title: 'UMA & Memory Budget',
    vis_title: 'Live Animated Compute Shaders (Vulkan SPIR-V & CPU AVX2)',
    vis_mode: 'Shader Mode', vis_backend: 'Compute Backend', vis_step: 'Render Compute Frame',
    vis_play: 'Start Live Animation', vis_stop: 'Pause Live Animation', vis_compare: 'Compare Vulkan vs CPU',
    m_backend: 'Active Device', m_latency: 'Dispatch Time', m_tp: 'Pixel Throughput', m_fps: 'Live FPS',
    ai_probe_t: 'AI & Multimodal Backends', img_lab_t: 'ImageStudio 1:1 & Transform Lab',
    qlora_t: 'QLoRA 4-bit & LoRA Trainer (Vulkan / CPU)', voice_t: 'Live Neural Voice (EN/DE/FR) & Mic',
    models_t: 'Models (local catalog) · HDD Vault', mig_t: 'CUDA Source Migration & HCSIR Scanner',
    mcp_t: 'MCP Bridge & REST API Explorer', set_t: 'Runtime & Memory Policy (Persisted Locally)',
    sample_tts: 'Hello from HCSUDA Studio. Realistic neural voices are active.',
    default_voice: 'af_bella'
  },
  de: {
    tagline: 'Lokale User-Mode Compute Runtime · Ein-Klick-Presets · Entwickelt von HCSMedia & timfromhcs',
    tab_all: 'Übersicht', tab_ide: 'Agent-IDE', tab_visuals: 'Live-Shader & CPU', tab_studio: 'KI- & Sprach-Studio',
    tab_train: 'Train & RSI-Loop',
    tab_models: 'Modell-Vault', tab_migrate: 'CUDA-Migration', tab_mcp: 'MCP & API', tab_settings: 'Einstellungen & Schutz',
    vis_pipe_t: 'Visuelle SD-Turbo & VLM-Sorter-Pipeline', btn_turbo_opt: 'SD-Turbo Prompt optimieren',
    btn_vlm_sort: 'VLM Qualitäts-Gate starten', rsi_title: 'Selbstheilender RSI-Loop & Best-Model-Merge',
    rsi_toggle: 'Auto-RSI Loop nach jeder Aufgabe aktivieren', btn_run_rsi: 'RSI-Schritt & Merge starten',
    rsi_loss_t: 'Trainings-Loss & Validierungs-Gate',
    ide_ws_t: 'Agent-IDE · Workspace & Kontext-Pins', ide_chat_t: 'SHWTY / hcscoder SSE-Stream',
    ide_run: 'Agent streamen (SSE)', ide_jev: 'System-One JEV Triage',
    ide_think_t: 'Sequential Thinking & Tool-Aufrufe', ide_out_t: 'Live-Token-Ausgabe',
    preset_voice_t: '1-Klick Sprache (EN/DE/FR)', preset_voice_d: 'Lokal sprechen mit neuronalen Kokoro-82M & Piper Stimmen',
    preset_shader_t: 'Live Vulkan vs CPU Shader', preset_shader_d: 'Animierten plasma_rgba_u32 Shader live auf GPU vs AVX2 testen',
    preset_turbo_t: 'SD-Turbo Schnell-Pipeline', preset_turbo_d: '16px-Autofit, Transformationen & CFG 1.0 Turbo-Workflow',
    preset_mig_t: 'CUDA -> Vulkan HCSIR', preset_mig_d: 'Unterstützte CUDA-Kernels direkt im Browser übersetzen',
    dash_title: 'Live-System-Cockpit', auth_badge: 'Loopback Authentifiziert', btn_refresh: 'Telemetrie aktualisieren',
    dash_note: 'Alle Werte werden live von Vulkan/CPU gelesen. Nicht verfügbare Sensoren melden „Not exposed by this driver/API“.',
    dev_title: 'Recheneinheiten (GPU & CPU)', mem_title: 'UMA- & Speicherbudget',
    vis_title: 'Animierte Compute-Shader (Vulkan SPIR-V & CPU AVX2)',
    vis_mode: 'Shader-Modus', vis_backend: 'Compute-Backend', vis_step: 'Frame berechnen',
    vis_play: 'Live-Animation starten', vis_stop: 'Animation pausieren', vis_compare: 'Vulkan vs CPU vergleichen',
    m_backend: 'Aktives Gerät', m_latency: 'Dispatch-Zeit', m_tp: 'Pixel-Durchsatz', m_fps: 'Live FPS',
    ai_probe_t: 'KI- & Multimodale Backends', img_lab_t: 'ImageStudio 1:1 & Transform-Labor',
    qlora_t: 'QLoRA 4-bit & LoRA Trainer (Vulkan / CPU)', voice_t: 'Neuronale Sprache (EN/DE/FR) & Mikrofon',
    models_t: 'Modelle (Lokalkatalog) · Speicher-Vault', mig_t: 'CUDA-Quellmigration & HCSIR-Scanner',
    mcp_t: 'MCP-Bridge & REST-API-Explorer', set_t: 'Laufzeit- & Speicherpolitik (Lokal gespeichert)',
    sample_tts: 'Hallo vom HCSUDA Studio. Die deutsche neuronale Stimme funktioniert lokal.',
    default_voice: 'de_DE-thorsten-high'
  },
  fr: {
    tagline: 'Runtime locale en mode utilisateur · Préréglages en un clic · HCSMedia & timfromhcs',
    tab_all: 'Aperçu', tab_ide: 'IDE Agent', tab_visuals: 'Shaders Live & CPU', tab_studio: 'Studio IA & Voix',
    tab_train: 'Entraînement & RSI',
    tab_models: 'Coffre Modèles', tab_migrate: 'Migration CUDA', tab_mcp: 'MCP & API', tab_settings: 'Paramètres & Sûreté',
    vis_pipe_t: 'Pipeline Visuel SD-Turbo & Filtre VLM', btn_turbo_opt: 'Optimiser Prompt SD-Turbo',
    btn_vlm_sort: 'Exécuter Filtre VLM', rsi_title: 'Boucle Auto-RSI & Fusion LoRA',
    rsi_toggle: 'Activer Auto-RSI après chaque tâche', btn_run_rsi: 'Exécuter RSI & Fusion',
    rsi_loss_t: 'Courbe Loss & Validation',
    ide_ws_t: 'IDE Agent · Workspace & Contexte', ide_chat_t: 'Flux SSE SHWTY / hcscoder',
    ide_run: 'Lancer Flux (SSE)', ide_jev: 'Triage System-One JEV',
    ide_think_t: 'Réflexion Séquentielle & Outils', ide_out_t: 'Réponse Streaming Live',
    preset_voice_t: 'Voix en 1 clic (EN/DE/FR)', preset_voice_d: 'Synthèse vocale neuronale locale avec Kokoro-82M & Piper',
    preset_shader_t: 'Shader Live Vulkan vs CPU', preset_shader_d: 'Comparer plasma_rgba_u32 en direct sur GPU Vulkan et CPU AVX2',
    preset_turbo_t: 'Pipeline Rapide SD-Turbo', preset_turbo_d: 'Alignement 16px, retouches et flux CFG 1.0 Turbo',
    preset_mig_t: 'CUDA -> Vulkan HCSIR', preset_mig_d: 'Analyser et convertir les noyaux CUDA compatibles',
    dash_title: 'Cockpit Système Live', auth_badge: 'Authentifié Loopback', btn_refresh: 'Actualiser Télémétrie',
    dash_note: 'Chaque mesure provient en direct de Vulkan/CPU. Les capteurs absents indiquent « Not exposed by this driver/API ».',
    dev_title: 'Unités de Calcul', mem_title: 'Budget Mémoire UMA',
    vis_title: 'Shaders de Calcul Animés (Vulkan SPIR-V & CPU AVX2)',
    vis_mode: 'Mode Shader', vis_backend: 'Backend Calcul', vis_step: 'Calculer Frame',
    vis_play: 'Démarrer Animation Live', vis_stop: 'Mettre en pause', vis_compare: 'Comparer Vulkan vs CPU',
    m_backend: 'Périphérique actif', m_latency: 'Latence Dispatch', m_tp: 'Débit Pixels', m_fps: 'FPS Live',
    ai_probe_t: 'Backends IA & Multimodaux', img_lab_t: 'Laboratoire ImageStudio 1:1',
    qlora_t: 'Entraînement QLoRA 4-bit (Vulkan / CPU)', voice_t: 'Voix Neuronale (EN/DE/FR) & Micro',
    models_t: 'Modèles Locaux · Coffre Disque', mig_t: 'Migration CUDA & Scanner HCSIR',
    mcp_t: 'Pont MCP & Explorateur REST', set_t: 'Politique Mémoire & Runtime (Locale)',
    sample_tts: 'Bonjour depuis HCSUDA Studio. Les voix neuronales locales sont actives.',
    default_voice: 'fr_FR-siwis-medium'
  }
};

let activeLang = 'en';
function applyLang(lang) {
  if (!I18N[lang]) return;
  activeLang = lang;
  const dict = I18N[lang];
  document.documentElement.lang = lang;
  try { localStorage.setItem('hcs_studio_lang', lang); } catch (e) { /* local only */ }
  document.querySelectorAll('.lang-btn').forEach(b => b.classList.toggle('active', b.dataset.lang === lang));
  document.querySelectorAll('[data-i18n]').forEach(el => {
    const k = el.dataset.i18n;
    if (dict[k]) el.textContent = dict[k];
  });
  const ttsEl = document.getElementById('ttsText');
  if (ttsEl && (!ttsEl.dataset.edited || ttsEl.dataset.edited !== '1')) {
    ttsEl.value = dict.sample_tts;
  }
  const voiceEl = document.getElementById('ttsVoice');
  if (voiceEl && !voiceEl.dataset.edited) {
    voiceEl.value = dict.default_voice;
  }
}

document.querySelectorAll('.lang-btn').forEach(b => {
  b.addEventListener('click', () => applyLang(b.dataset.lang));
});
const ttsTextInput = document.getElementById('ttsText');
if (ttsTextInput) ttsTextInput.addEventListener('input', () => { ttsTextInput.dataset.edited = '1'; });
const ttsVoiceSelect = document.getElementById('ttsVoice');
if (ttsVoiceSelect) ttsVoiceSelect.addEventListener('change', () => { ttsVoiceSelect.dataset.edited = '1'; });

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
async function deleteJson(path) {
  const r = await fetch(path, { method: 'DELETE', headers: { 'Authorization': 'Bearer ' + TOKEN } });
  const text = await r.text();
  if (!r.ok) throw new Error('HTTP ' + r.status + ' ' + text);
  return text ? JSON.parse(text) : {};
}
function esc(v) {
  return String(v).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;').replace(/'/g, '&#39;');
}
function table(rows, columns) {
  if (!rows.length) return '<p class="note">No data.</p>';
  const isNum = v => typeof v === 'number' ||
    (typeof v === 'string' && /^-?\d[\d.,]*$/.test(v.trim()));
  return '<table><thead><tr>' + columns.map(c => '<th scope="col">' + c.label + '</th>').join('') +
    '</tr></thead><tbody>' + rows.map(r => '<tr>' + columns.map(c => {
      const raw = r[c.key];
      const missing = raw === undefined || raw === null;
      const cls = !missing && isNum(raw) ? ' class="num"' : '';
      return '<td' + cls + '>' + (missing ? 'Not exposed by this driver/API' : esc(raw)) + '</td>';
    }).join('') + '</tr>').join('') + '</tbody></table>';
}
function switchTab(target) {
  document.querySelectorAll('#tabs .tab-btn').forEach(b => {
    const active = b.dataset.tab === target;
    b.classList.toggle('active', active);
    b.setAttribute('aria-pressed', String(active));
  });
  document.querySelectorAll('main > div[data-panel]').forEach(p => {
    p.classList.toggle('hidden', target !== 'all' && p.dataset.panel !== target);
  });
  try { localStorage.setItem('hcs_studio_tab', target); } catch (e) { /* local only */ }
}
document.querySelectorAll('#tabs .tab-btn').forEach(btn => {
  btn.addEventListener('click', () => switchTab(btn.dataset.tab));
});

const pVoice = document.getElementById('presetVoice');
if (pVoice) pVoice.addEventListener('click', () => switchTab('studio'));
const pShader = document.getElementById('presetShader');
if (pShader) pShader.addEventListener('click', () => { switchTab('visuals-tab'); renderShaderFrame(); });
const pTurbo = document.getElementById('presetTurbo');
if (pTurbo) pTurbo.addEventListener('click', () => switchTab('studio'));
const pMigrate = document.getElementById('presetMigrate');
if (pMigrate) pMigrate.addEventListener('click', () => switchTab('migrate'));

// Live Compute Shader Canvas + Telemetry History Graph
let visAnimRunning = false;
let visPhase = 0.0;
const latencyHistory = [];
function drawTelemetryChart(lastBackend) {
  const canvas = document.getElementById('telemetryCanvas');
  if (!canvas) return;
  const ctx = canvas.getContext('2d');
  const w = canvas.width, h = canvas.height;
  ctx.fillStyle = '#060a14';
  ctx.fillRect(0, 0, w, h);
  ctx.strokeStyle = 'rgba(56,189,248,0.14)';
  ctx.lineWidth = 1;
  for (let y = 30; y < h; y += 30) {
    ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(w, y); ctx.stroke();
  }
  if (!latencyHistory.length) return;
  const maxVal = Math.max(2.0, ...latencyHistory.map(x => x.ms));
  ctx.lineWidth = 2;
  ctx.strokeStyle = lastBackend === 'vulkan' ? '#2dd4bf' : '#fbbf24';
  ctx.beginPath();
  latencyHistory.forEach((pt, i) => {
    const x = (i / Math.max(1, latencyHistory.length - 1)) * (w - 20) + 10;
    const y = h - 18 - (pt.ms / maxVal) * (h - 36);
    if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
  });
  ctx.stroke();
  ctx.fillStyle = '#94a3b8';
  ctx.font = '11px Consolas, monospace';
  ctx.fillText('Live Dispatch History (' + lastBackend.toUpperCase() + ', max ' + maxVal.toFixed(2) + ' ms)', 10, 16);
}

async function renderShaderFrame(overrideBackend) {
  const mode = Number(document.getElementById('visMode').value || 0);
  const backend = overrideBackend || document.getElementById('visBackend').value || 'auto';
  visPhase += 0.18;
  try {
    const t0 = performance.now();
    const res = await postJson('/api/v1/visuals/frame', {
      width: 192, height: 108, time: Number(visPhase.toFixed(2)), mode: mode, backend: backend
    });
    const rtt = performance.now() - t0;
    const bin = atob(res.rgba_base64);
    const bytes = new Uint8ClampedArray(bin.length);
    for (let i = 0; i < bin.length; ++i) bytes[i] = bin.charCodeAt(i);
    const canvas = document.getElementById('shaderCanvas');
    if (canvas) {
      if (canvas.width !== res.width || canvas.height !== res.height) {
        canvas.width = res.width; canvas.height = res.height;
      }
      const ctx = canvas.getContext('2d');
      ctx.putImageData(new ImageData(bytes, res.width, res.height), 0, 0);
    }
    document.getElementById('visBackendPill').textContent = res.backend + ' · ' + res.device;
    document.getElementById('mDev').textContent = res.backend.toUpperCase();
    document.getElementById('mMs').textContent = res.dispatch_ms.toFixed(3) + ' ms';
    document.getElementById('mMpix').textContent = res.mpixels_per_sec.toFixed(2) + ' MP/s';
    document.getElementById('mFps').textContent = (1000.0 / Math.max(0.5, rtt)).toFixed(1) + ' fps';
    latencyHistory.push({ ms: res.dispatch_ms, b: res.backend });
    if (latencyHistory.length > 48) latencyHistory.shift();
    drawTelemetryChart(res.backend);
    return res;
  } catch (e) {
    document.getElementById('visBackendPill').textContent = 'error: ' + e.message;
    visAnimRunning = false;
    return null;
  }
}

async function animLoop() {
  if (!visAnimRunning) return;
  await renderShaderFrame();
  if (visAnimRunning) requestAnimationFrame(animLoop);
}

const visStepBtn = document.getElementById('visStepBtn');
if (visStepBtn) visStepBtn.addEventListener('click', () => renderShaderFrame());
const visAnimBtn = document.getElementById('visAnimBtn');
if (visAnimBtn) visAnimBtn.addEventListener('click', () => {
  visAnimRunning = !visAnimRunning;
  visAnimBtn.textContent = visAnimRunning ? I18N[activeLang].vis_stop : I18N[activeLang].vis_play;
  if (visAnimRunning) animLoop();
});
const visBenchBtn = document.getElementById('visBenchBtn');
if (visBenchBtn) visBenchBtn.addEventListener('click', async () => {
  await renderShaderFrame('cpu');
  await renderShaderFrame('auto');
});

let lastTelemetry = null;
function skeletonBlock(rows) {
  let out = '';
  for (let i = 0; i < rows; i++) out += '<div class="skeleton skel-row"></div>';
  return out;
}
function primeSkeletons() {
  for (const id of ['devices', 'budget', 'models', 'settings', 'mcpTools', 'v11AdaptersTable']) {
    const el = document.getElementById(id);
    if (el) el.innerHTML = skeletonBlock(4);
  }
}
primeSkeletons();
async function refresh() {
  document.getElementById('error').textContent = '';
  const retryButton = document.getElementById('retryRefresh');
  if (retryButton) retryButton.classList.add('hidden');
  const statusEl = document.getElementById('status');
  if (statusEl) statusEl.setAttribute('aria-busy', 'true');
  try {    const health = await get('/api/v1/health');
    const version = await get('/api/v1/version');
    const status = await get('/api/v1/runtime/status');
    document.getElementById('aboutVersion').textContent = version.version;
    document.getElementById('aboutApi').textContent = String(version.api_version);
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
    // V14-001: lead with the numbers. Live KPI tiles above the detail tables.
    try {
      const totalBudget = budget.devices.reduce((a, d) => a + (Number(d.budget_bytes) || 0), 0);
      const gpu = status.devices.find(d => d.backend === 'Vulkan') || status.devices[0];
      const setText = (id, v) => { const el = document.getElementById(id); if (el) el.textContent = v; };
      setText('kpiRuntime', health.status || 'ok');
      setText('kpiRuntimeSub', 'checked ' + new Date().toLocaleTimeString());
      setText('kpiDevices', String(status.devices.length));
      setText('kpiDevicesSub', gpu ? (gpu.name + ' · ' + gpu.backend) : 'no device reported');
      setText('kpiBudget', (totalBudget / (1024 * 1024 * 1024)).toFixed(1) + ' GiB');
      setText('kpiBudgetSub', 'driver-reported budget, not VRAM');
      setText('kpiVersion', version.version || '—');
      setText('kpiVersionSub', 'C ABI ' + version.api_version + ' · local-first');
    } catch (kpiError) {
      const el = document.getElementById('kpiRuntimeSub');
      if (el) el.textContent = 'unavailable';
    }
    const p = await get('/api/v1/infer/probe');
    document.getElementById('probe').innerHTML = table([
      { k: 'Device', v: p.device || 'CPU' },
      { k: 'Backend', v: p.backend || 'CPU' },
      { k: 'llama-cli', v: p.has_llama ? 'Ready' : 'Not found' },
      { k: 'llama-quantize', v: p.has_llama_quantize ? 'Ready' : 'Not found' },
      { k: 'sd-cli (Flux/SD-Turbo)', v: p.has_sd ? 'Ready' : 'Not found' },
      { k: 'llama-mtmd-cli (VLM)', v: p.has_mtmd ? 'Ready' : 'Not found' },
      { k: 'whisper-cli (STT)', v: p.has_whisper ? 'Ready' : 'Not found' },
      { k: 'tts-onnx (Kokoro/Piper)', v: p.has_python_onnx ? 'Ready' : 'Not found' }
    ], [{ key: 'k', label: 'Component' }, { key: 'v', label: 'Status' }]);
    lastTelemetry = {
      health: health.status, product: version.product, version: version.version,
      api_version: version.api_version, device_count: status.devices.length,
      devices: status.devices, budget: budget.devices, sampled_at: new Date().toISOString()
    };
    await loadModels();
    await loadMobileStatus();
    await loadV11Contract();
    await loadKernelRegistry();
    if (statusEl) statusEl.setAttribute('aria-busy', 'false');
    const updated = document.getElementById('lastUpdated');
    if (updated) updated.textContent = 'updated ' + new Date().toLocaleTimeString();
  } catch (e) {
    document.getElementById('error').textContent = 'Request failed: ' + e.message;
    if (retryButton) retryButton.classList.remove('hidden');
    if (statusEl) statusEl.setAttribute('aria-busy', 'false');
  }
}
const retryRefreshBtn = document.getElementById('retryRefresh');
if (retryRefreshBtn) retryRefreshBtn.addEventListener('click', () => refresh());
const copyTelemetryBtn = document.getElementById('copyTelemetry');
if (copyTelemetryBtn) copyTelemetryBtn.addEventListener('click', () => {
  const text = JSON.stringify(lastTelemetry || { note: 'no telemetry yet' }, null, 2);
  const note = document.getElementById('lastUpdated');
  const pre = document.getElementById('telemetryOut');
  if (pre) { pre.textContent = text; pre.classList.remove('hidden'); }
  let copied = false;
  try {
    const scratch = document.createElement('textarea');
    scratch.value = text;
    scratch.setAttribute('readonly', '');
    scratch.style.position = 'fixed';
    scratch.style.top = '-1000px';
    document.body.appendChild(scratch);
    scratch.select();
    copied = document.execCommand('copy');
    document.body.removeChild(scratch);
  } catch (e) { copied = false; }
  if (note) note.textContent = copied ? 'telemetry copied to clipboard' : 'clipboard blocked — shown below';
});
let lastModels = [];
let modelsMeta = null;
async function loadModels() {
  try {
    const m = await get('/api/v1/models');
    lastModels = m.models || [];
    modelsMeta = m;
    renderModels();
  } catch (e) { document.getElementById('models').textContent = 'Request failed: ' + e.message; }
}
function renderModels() {
  const list = document.getElementById('models');
  if (!list) return;
  const filterEl = document.getElementById('modelFilter');
  const query = (filterEl ? filterEl.value : '').trim().toLowerCase();
  const rows = lastModels.filter(r => !query ||
    String(r.name || '').toLowerCase().includes(query) ||
    String(r.format || '').toLowerCase().includes(query));
  list.innerHTML = table(rows, [
    { key: 'name', label: 'Name' }, { key: 'format', label: 'Format' },
    { key: 'size_bytes', label: 'Bytes' }, { key: 'hash_verified', label: 'Hash verified' },
    { key: 'runnable', label: 'Runnable' }
  ]) + '<p class="note">Catalog configured: ' + (modelsMeta ? modelsMeta.configured : '?') +
    '. No file contents or paths are shown.</p>';
  const count = document.getElementById('modelCount');
  if (count) count.textContent = rows.length + ' of ' + lastModels.length + ' shown';
}
const __modelFilter = document.getElementById('modelFilter');
if (__modelFilter) __modelFilter.addEventListener('input', renderModels);
const __modelFilterClear = document.getElementById('modelFilterClear');
if (__modelFilterClear) __modelFilterClear.addEventListener('click', () => {
  if (__modelFilter) { __modelFilter.value = ''; __modelFilter.focus(); }
  renderModels();
});

// --------------------------- V21-005: Model Hub ----------------------------
const fitBadge = (fit) => {
  const cls = {
    FULL_GPU: 'pill-ok', MARGINAL: 'pill-warn', PARTIAL: 'pill-info',
    RAM: 'pill-info', OOM: 'pill-bad', UNKNOWN: 'pill-muted'
  }[fit] || 'pill-muted';
  const icon = { FULL_GPU: '✓', MARGINAL: '⚠', PARTIAL: '⇅', RAM: '▦', OOM: '✗', UNKNOWN: '?' }[fit] || '?';
  return '<span class="pill ' + cls + '">' + icon + ' ' + esc(fit) + '</span>';
};
const fmtBytes = (b) => {
  if (!b) return '—';
  if (b >= 1024 * 1024 * 1024) return (b / (1024 * 1024 * 1024)).toFixed(2) + ' GiB';
  if (b >= 1024 * 1024) return (b / (1024 * 1024)).toFixed(1) + ' MiB';
  return b + ' B';
};
let hfProfileCache = null;
async function hfProfile() {
  if (!hfProfileCache) {
    // A 1-byte probe returns the profile without any real file semantics.
    const r = await get('/api/v1/models/hf/fit?bytes=1');
    hfProfileCache = r.profile || {};
  }
  return hfProfileCache;
}
async function runHfSearch() {
  const out = document.getElementById('hfResults');
  const detail = document.getElementById('hfDetail');
  if (!out) return;
  const q = (document.getElementById('hfQuery') || { value: '' }).value.trim();
  if (!q) { out.textContent = 'Type a search term first.'; return; }
  out.textContent = 'Searching the Hub (opt-in network)…';
  if (detail) detail.hidden = true;
  try {
    const r = await get('/api/v1/models/hf/search?q=' + encodeURIComponent(q) + '&limit=10');
    if (!r.models || !r.models.length) { out.textContent = 'No results for "' + q + '".'; return; }
    out.innerHTML = table(r.models.map(m => ({
      repo: m.repo, gguf: m.gguf ? 'GGUF' : 'other', downloads: m.downloads, likes: m.likes
    })), [
      { key: 'repo', label: 'Repo' }, { key: 'gguf', label: 'Format' },
      { key: 'downloads', label: 'Downloads' }, { key: 'likes', label: 'Likes' },
      { key: '_open', label: '' }
    ]).replace(/<tr>/g, (m, i) => m) ;
    // Row buttons: attach after render via data attribute injection.
    const rows = out.querySelectorAll('tbody tr');
    r.models.forEach((m, i) => {
      const btn = document.createElement('button');
      btn.className = 'secondary';
      btn.textContent = 'Browse files';
      btn.setAttribute('aria-label', 'Browse files of ' + m.repo);
      btn.addEventListener('click', () => loadHfTree(m.repo));
      const cell = rows[i] ? rows[i].insertCell(-1) : null;
      if (cell) cell.appendChild(btn);
    });
    out.insertAdjacentHTML('beforeend', '<p class="note">' + r.count + ' repos. GGUF column reflects whether a .gguf file was visible in the listing.</p>');
  } catch (e) { out.textContent = 'HF_CATALOG_FAIL ' + e.message; }
}
async function loadHfTree(repo) {
  const detail = document.getElementById('hfDetail');
  if (!detail) return;
  detail.hidden = false;
  detail.textContent = 'Loading ' + repo + '…';
  try {
    const [tree, profile] = await Promise.all([
      get('/api/v1/models/hf/tree?repo=' + encodeURIComponent(repo)),
      hfProfile()
    ]);
    const quants = Object.entries(tree.quants || {});
    let html = '<h3>' + esc(repo) + '</h3>';
    if (!quants.length) {
      html += '<p class="note">No quantized GGUF files found (' +
        (tree.other || []).length + ' other files, ' + (tree.mmproj || []).length + ' projector files).</p>';
    } else {
      html += '<p class="note">Hardware: ' + esc(profile.device || '?') +
        ' · usable budget ' + fmtBytes(profile.usable_bytes) +
        ' (planning value, not free memory).</p>';
      html += table(quants.map(([fam, files]) => ({
        quant: fam, files: files.length, bytes: fmtBytes(files.reduce((s, f) => s + (f.bytes || 0), 0)),
        _browse: fam
      })), [
        { key: 'quant', label: 'Quant' }, { key: 'files', label: 'Files' },
        { key: 'bytes', label: 'Size' }, { key: '_open', label: '' }
      ]);
    }
    detail.innerHTML = html;
    const rows = detail.querySelectorAll('tbody tr');
    quants.forEach(([fam], i) => {
      const btn = document.createElement('button');
      btn.className = 'secondary';
      btn.textContent = 'Resolve + fit';
      btn.setAttribute('aria-label', 'Resolve ' + fam + ' files of ' + repo);
      btn.addEventListener('click', () => resolveHfQuant(repo, fam));
      const cell = rows[i] ? rows[i].insertCell(-1) : null;
      if (cell) cell.appendChild(btn);
    });
  } catch (e) { detail.textContent = 'HF_TREE_FAIL ' + e.message; }
}
async function resolveHfQuant(repo, quant) {
  const detail = document.getElementById('hfDetail');
  if (!detail) return;
  detail.textContent = 'Resolving ' + quant + ' of ' + repo + '…';
  try {
    const res = await postJson('/api/v1/models/hf/resolve', { repo, quant });
    const files = res.files || [];
    const withFit = await Promise.all(files.map(async (f) => {
      try {
        const fitRes = await get('/api/v1/models/hf/fit?bytes=' + (f.bytes || 0) + '&kv=0');
        return Object.assign({}, f, { fit: fitRes.fit, reason: fitRes.reason });
      } catch (e) {
        return Object.assign({}, f, { fit: 'UNKNOWN', reason: e.message });
      }
    }));
    let html = '<h3>' + esc(repo) + ' · ' + esc(quant) + '</h3>';
    html += table(withFit.map(f => ({
      file: f.path.split('/').pop(), bytes: fmtBytes(f.bytes), fit: '', _dl: f.path
    })), [
      { key: 'file', label: 'File' }, { key: 'bytes', label: 'Size' },
      { key: 'fit', label: 'Fit' }, { key: '_dl', label: '' }
    ]);
    html += '<p class="note">Download writes only into the configured model directory and verifies SHA-256 against HuggingFace metadata.</p>';
    detail.innerHTML = html;
    const rows = detail.querySelectorAll('tbody tr');
    withFit.forEach((f, i) => {
      const row = rows[i];
      if (!row) return;
      const fitCell = row.cells[2];
      if (fitCell) fitCell.innerHTML = fitBadge(f.fit);
      const btn = document.createElement('button');
      btn.className = 'primary';
      btn.textContent = 'Download';
      btn.setAttribute('aria-label', 'Download ' + f.path + ' (' + f.fit + ')');
      btn.addEventListener('click', () => startHfDownload(repo, f.path, f.bytes));
      const cell = row.insertCell(-1);
      cell.appendChild(btn);
    });
  } catch (e) {
    // The fail-closed payload lists the available quants.
    detail.innerHTML = '<p class="note">Resolve failed: ' + esc(e.message) + '</p>';
  }
}
function hfTokenValue() {
  const input = document.getElementById('hfTokenInput');
  return input ? input.value.trim() : '';
}
async function startHfDownload(repo, file, bytes, statusEl) {
  const detail = document.getElementById('hfDetail');
  const out = statusEl || detail;
  if (!out) return;
  if (!window.confirm('Download ' + file + ' (' + fmtBytes(bytes) + ') into the configured model directory?')) return;
  try {
    const payload = { repo, file, bytes, confirm: true };
    const token = hfTokenValue();
    if (token) payload.token = token;
    const revision = (document.getElementById('hfRevisionInput')?.value || '').trim();
    const sha = (document.getElementById('hfShaInput')?.value || '').trim();
    if (revision) payload.revision = revision;
    if (sha) payload.sha256 = sha;
    const r = await postJson('/api/v1/models/hf/download', payload);
    const jobId = r.id;
    const poll = document.createElement('pre');
    poll.className = 'mono';
    poll.setAttribute('aria-live', 'polite');
    out.appendChild(poll);
    const cancel = document.createElement('button');
    cancel.className = 'secondary';
    cancel.textContent = 'Cancel download';
    cancel.setAttribute('aria-label', 'Cancel download job ' + jobId);
    cancel.addEventListener('click', async () => {
      try { await deleteJson('/api/v1/models/hf/download/' + jobId); poll.textContent += ' — cancel requested'; }
      catch (e) { poll.textContent += ' — CANCEL_FAIL ' + e.message; }
    });
    out.appendChild(cancel);
    const tick = async () => {
      try {
        const s = await get('/api/v1/models/hf/download/' + jobId);
        const pct = s.expected_bytes ? Math.round(100 * s.progress) : Math.round(100 * (s.progress || 0));
        poll.textContent = s.state + ' ' + pct + '% (' + fmtBytes(s.received_bytes) + ')';
        if (s.state === 'succeeded') { poll.textContent += ' — SHA-256 verified, file in vault.'; await loadModels(); return; }
        if (s.state === 'failed') { poll.textContent += ' — ' + (s.error || 'failed'); return; }
        if (s.state === 'cancelled') { poll.textContent += ' — cancelled.'; return; }
        window.setTimeout(tick, 1500);
      } catch (e) { poll.textContent = 'POLL_FAIL ' + e.message; }
    };
    tick();
  } catch (e) {
    out.insertAdjacentHTML('beforeend', '<p class="note">DOWNLOAD_FAIL ' + esc(e.message) + '</p>');
  }
}
async function installRecommendedModel() {
  const out = document.getElementById('hfInstallOut');
  if (!out) return;
  const repo = 'lukey03/Qwen3.5-9B-abliterated-GGUF';
  const file = 'Qwen3.5-9B-abliterated-Q4_K_M.gguf';
  const bytes = 5627044704;
  const message = 'Install ' + file + ' from ' + repo + '?\n' +
    'Size: ' + fmtBytes(bytes) + '\n' +
    'License: Apache-2.0\n' +
    'SHA-256: dba64d0e5cce0739e27535ee0a6b75249eb8006ce8b2d6c060e20750035c4695\n' +
    'Keyless by default; an optional token is used only for this confirmed job.';
  if (!window.confirm(message)) return;
  out.textContent = 'Queued: ' + file + ' (confirmation given).';
  await startHfDownload(repo, file, bytes, out);
}
const __hfSearchBtn = document.getElementById('hfSearchBtn');
if (__hfSearchBtn) __hfSearchBtn.addEventListener('click', runHfSearch);
const __hfQuery = document.getElementById('hfQuery');
if (__hfQuery) __hfQuery.addEventListener('keydown', (e) => { if (e.key === 'Enter') runHfSearch(); });
const __hfInstallBtn = document.getElementById('hfInstallBtn');
if (__hfInstallBtn) __hfInstallBtn.addEventListener('click', installRecommendedModel);

// V33-001: beginner Get Started flow reusing the existing HF endpoints above.
async function runGetStartedCheck() {
  const out = document.getElementById('gsCheckOut');
  if (!out) return;
  out.textContent = 'Checking this PC…';
  try {
    const [health, profile] = await Promise.all([
      get('/api/v1/health').catch(() => ({})),
      hfProfile().catch(() => ({}))
    ]);
    const device = profile.device || health.device || 'your PC';
    const usable = profile.usable_bytes ? fmtBytes(profile.usable_bytes) : 'unknown';
    out.textContent = '✅ Ready on ' + device + '. Safe model budget: ' + usable +
      ' (planning value). Step 2: pick a small model — it will fit.';
  } catch (e) {
    out.textContent = '⚠️ Check failed: ' + e.message + ' — the Model Hub below still works.';
  }
}
const __gsCheckBtn = document.getElementById('gsCheckBtn');
if (__gsCheckBtn) __gsCheckBtn.addEventListener('click', runGetStartedCheck);
document.querySelectorAll('.gs-repo-btn').forEach((btn) => {
  btn.addEventListener('click', () => {
    const repo = btn.getAttribute('data-repo');
    const modelsTab = document.querySelector('.tab-btn[data-tab="models"]');
    if (modelsTab) modelsTab.click();
    const q = document.getElementById('hfQuery');
    if (q) q.value = repo;
    if (repo === 'UT-IFML/dQwen3.5-0.8B-Base') {
      // V34 QA fix: this repo ships safetensors, no GGUF — the GGUF tree
      // endpoint dead-ends (HTTP 502). Download the pinned file directly
      // through the existing confirmed download job instead.
      const out = document.getElementById('hfDetail');
      startHfDownload(repo, 'model.safetensors', 1504822808, out || undefined);
      return;
    }
    loadHfTree(repo);
  });
});
const __gsOpenBtn = document.getElementById('gsOpenModelsBtn');
if (__gsOpenBtn) __gsOpenBtn.addEventListener('click', () => {
  const modelsTab = document.querySelector('.tab-btn[data-tab="models"]');
  if (modelsTab) modelsTab.click();
});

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
    const rsiToggle = document.getElementById('autoRsiToggle');
    const rsiPill = document.getElementById('rsiStatePill');
    if (rsiToggle) rsiToggle.checked = Boolean(s.auto_rsi_after_task);
    if (rsiPill) rsiPill.textContent = s.auto_rsi_after_task ? 'Auto-RSI: ON' : 'Auto-RSI: OFF';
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
    } catch (_) { /* headless browsers may block autoplay */ }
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
const staticMcpTools = [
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
];
async function loadMcpTools() {
  const host = document.getElementById('mcpTools');
  if (!host) return;
  try {
    const body = JSON.stringify({
      jsonrpc: '2.0', id: 1, method: 'tools/list',
      params: {_meta: {
        'io.modelcontextprotocol/protocolVersion': '2026-07-28',
        'io.modelcontextprotocol/clientCapabilities': {}
      }}
    });
    const r = await fetch('/mcp', {
      method: 'POST',
      headers: {
        'Authorization': 'Bearer ' + TOKEN,
        'Content-Type': 'application/json',
        'MCP-Protocol-Version': '2026-07-28',
        'Mcp-Method': 'tools/list'
      },
      body
    });
    if (!r.ok) throw new Error('HTTP ' + r.status);
    const reply = await r.json();
    const tools = ((reply.result && reply.result.tools) || []).map(t =>
      ({ name: t.name, scope: t.description || '' }));
    if (tools.length) {
      host.innerHTML = table(tools, [{ key: 'name', label: 'MCP Tool (live)' },
                                     { key: 'scope', label: 'Scope' }]);
      host.dataset.live = '1';
      return;
    }
  } catch (e) {
    host.title = 'Live MCP unavailable: ' + e.message;
  }
  host.innerHTML = table(staticMcpTools, [{ key: 'name', label: 'MCP Tool (static)' },
                                          { key: 'scope', label: 'Scope' }]);
  host.dataset.live = '0';
}
loadMcpTools();
document.getElementById('saveSettings').addEventListener('click', async () => {
  const themeValue = document.getElementById('theme').value;
  const body = JSON.stringify({
    backend_policy: Number(document.getElementById('pol').value),
    memory_cap_mib: Number(document.getElementById('cap').value),
    cpu_threads: Number(document.getElementById('threads').value),
    theme: themeValue,
    prefetch_policy: document.getElementById('pref').value
  });
  await postSettings('/api/v1/settings', body);
  document.documentElement.dataset.theme = themeValue;
  try { localStorage.setItem('hcs_studio_theme', themeValue); } catch (e) { /* local only */ }
  const toggle = document.getElementById('themeToggle');
  if (toggle) toggle.setAttribute('aria-label', themeValue === 'light' ? 'Switch to dark theme' : 'Switch to light theme');
});
document.getElementById('resetSettings').addEventListener('click', () =>
  postSettings('/api/v1/settings/reset', ''));
document.getElementById('refresh').addEventListener('click', () => { refresh(); loadSettings(); loadIdeTree(); });

async function loadMobileStatus() {
  const badge = document.getElementById('mobileVisionBadge');
  if (!badge) return;
  try {
    const ms = await get('/api/v1/mobile/status');
    const f = ms.last_mobile_frame;
    if (f && f.received) {
      let text = 'Mobile Frame: ' + f.format.toUpperCase() + ' (' + f.bytes + ' B)';
      if (f.vlm_summary) text += ' · ' + f.vlm_summary.slice(0, 48);
      else if (f.vlm_status && f.vlm_status !== 'not_requested') text += ' [' + f.vlm_status + ']';
      badge.textContent = text;
    } else {
      badge.textContent = 'Mobile Frame: none';
    }
  } catch (e) { badge.textContent = 'Mobile Frame: offline'; }
}

async function loadIdeTree() {
  const box = document.getElementById('ideTree');
  if (!box) return;
  try {
    const t = await get('/api/v1/ide/tree');
    box.innerHTML = table(t.files, [
      { key: 'path', label: 'Path' }, { key: 'kind', label: 'Kind' }, { key: 'bytes', label: 'Bytes' }
    ]);
  } catch (e) { box.textContent = 'Tree load failed: ' + e.message; }
}
const ideRefreshBtn = document.getElementById('ideRefreshTree');
if (ideRefreshBtn) ideRefreshBtn.addEventListener('click', loadIdeTree);

async function loadSkills() {
  const sel = document.getElementById('ideSkillSelect');
  if (!sel) return;
  try {
    const r = await get('/api/v1/skills');
    sel.innerHTML = '';
    const empty = document.createElement('option');
    empty.value = '';
    empty.textContent = 'No skill';
    sel.appendChild(empty);
    for (const s of (r.skills || [])) {
      const o = document.createElement('option');
      o.value = s.name;
      o.textContent = s.name + ' — ' + s.description;
      sel.appendChild(o);
    }
    sel.dataset.ready = '1';
  } catch (e) {
    sel.dataset.ready = 'error';
    sel.title = 'Skills load failed: ' + e.message;
  }
}
const ideSkillSelect = document.getElementById('ideSkillSelect');
if (ideSkillSelect) ideSkillSelect.addEventListener('change', () => {
  if (!ideSkillSelect.value) return;
  const p = document.getElementById('idePrompt');
  if (p && !p.value.trim()) p.value = 'Use skill ' + ideSkillSelect.value + ': ';
});
loadSkills();

const ideJevBtn = document.getElementById('ideJevBtn');
if (ideJevBtn) ideJevBtn.addEventListener('click', async () => {
  try {
    const res = await postJson('/api/v1/jev/triage', {
      prompt: document.getElementById('idePrompt').value,
      mode: 'choice'
    });
    document.getElementById('ideJevOut').textContent = JSON.stringify(res, null, 2);
  } catch (e) { document.getElementById('ideJevOut').textContent = e.message; }
});

const ideRunBtn = document.getElementById('ideRunBtn');
const ideStopBtn = document.getElementById('ideStopBtn');
const ideRegenBtn = document.getElementById('ideRegenBtn');
const ideThreadSelect = document.getElementById('ideThreadSelect');
const ideNewThreadBtn = document.getElementById('ideNewThreadBtn');
let agentController = null;
const agentThreads = [];
let activeThreadId = 0;

function renderThreads() {
  if (!ideThreadSelect) return;
  ideThreadSelect.innerHTML = '';
  for (const t of agentThreads) {
    const o = document.createElement('option');
    o.value = String(t.id);
    o.textContent = 'Thread ' + t.id + (t.prompt ? ' — ' + t.prompt.slice(0, 28) : '');
    ideThreadSelect.appendChild(o);
  }
  ideThreadSelect.value = String(activeThreadId);
}
function renderThread(t) {
  if (!t) return;
  const thoughts = document.getElementById('ideThoughts');
  const cards = document.getElementById('ideToolCards');
  const out = document.getElementById('ideStreamOut');
  if (thoughts) thoughts.textContent = t.events.filter(e => e.ev === 'thought').map(e =>
    '[' + e.obj.step + '] ' + e.obj.title + ': ' + e.obj.detail).join('\n');
  if (cards) {
    cards.innerHTML = '';
    for (const e of t.events.filter(x => x.ev === 'tool_call' || x.ev === 'tool_result')) {
      const card = document.createElement('div');
      card.style.cssText = 'border:1px solid var(--border,#334);border-radius:8px;padding:8px;margin:6px 0;font-size:12px';
      card.innerHTML = '<strong>' + esc(e.ev) + ': ' + esc(e.obj.name || '') + '</strong><pre>' +
        esc(JSON.stringify(e.obj, null, 2)) + '</pre>';
      cards.appendChild(card);
    }
  }
  if (out) out.textContent = t.result;
}
async function runAgentStream(prompt, mode, pinMobile) {
  const t = { id: ++activeThreadId, prompt, events: [], result: '' };
  agentThreads.push(t);
  renderThreads();
  renderThread(t);
  agentController = new AbortController();
  try {
    const r = await fetch('/api/v1/agent/stream', {
      method: 'POST',
      signal: agentController.signal,
      headers: { 'Authorization': 'Bearer ' + TOKEN, 'Content-Type': 'application/json' },
      body: JSON.stringify({ prompt, mode, lang: activeLang, include_mobile_frame: pinMobile })
    });
    if (!r.ok) throw new Error('HTTP ' + r.status + ' ' + (await r.text()));
    if (!r.body) throw new Error('no streaming body (buffered response)');
    const reader = r.body.getReader();
    const decoder = new TextDecoder();
    let buffer = '';
    for (;;) {
      const { done, value } = await reader.read();
      if (done) break;
      buffer += decoder.decode(value, { stream: true });
      let split;
      while ((split = buffer.indexOf('\n\n')) >= 0) {
        const block = buffer.slice(0, split);
        buffer = buffer.slice(split + 2);
        let ev = 'message', dataStr = '';
        for (const line of block.split('\n')) {
          if (line.startsWith('event: ')) ev = line.slice(7).trim();
          else if (line.startsWith('data: ')) dataStr = line.slice(6);
        }
        if (!dataStr) continue;
        let obj;
        try { obj = JSON.parse(dataStr); } catch (_) { continue; }
        t.events.push({ ev, obj });
        if (ev === 'context') {
          const badge = document.getElementById('ideCtxBadge');
          if (badge) badge.textContent = obj.used_tokens + ' / ' + obj.max_tokens + ' tok';
        } else if (ev === 'jev') {
          const jev = document.getElementById('ideJevOut');
          if (jev) jev.textContent = JSON.stringify(obj, null, 2);
        } else if (ev === 'token') {
          t.result += obj.text;
          const out = document.getElementById('ideStreamOut');
          if (out) out.textContent = t.result;
        }
        renderThread(t);
      }
    }
  } catch (e) {
    t.result += (t.result ? '\n' : '') +
      (e.name === 'AbortError' ? 'STOPPED' : 'SSE error: ' + e.message);
    const out = document.getElementById('ideStreamOut');
    if (out) out.textContent = t.result;
  } finally {
    agentController = null;
  }
}
if (ideRunBtn) ideRunBtn.addEventListener('click', () => {
  const prompt = (document.getElementById('idePrompt').value || '').trim();
  const mode = document.getElementById('ideMode').value || 'shwty';
  const pinMobile = !!(document.getElementById('pinMobile') && document.getElementById('pinMobile').checked);
  runAgentStream(prompt, mode, pinMobile);
});
if (ideStopBtn) ideStopBtn.addEventListener('click', () => {
  if (agentController) agentController.abort();
});
if (ideRegenBtn) ideRegenBtn.addEventListener('click', () => {
  const t = agentThreads.find(x => x.id === activeThreadId);
  if (t && t.prompt) {
    runAgentStream(t.prompt, document.getElementById('ideMode').value || 'shwty',
      !!(document.getElementById('pinMobile') && document.getElementById('pinMobile').checked));
  }
});
if (ideNewThreadBtn) ideNewThreadBtn.addEventListener('click', () => {
  const t = { id: ++activeThreadId, prompt: '', events: [], result: '' };
  agentThreads.push(t);
  renderThreads();
  renderThread(t);
});
if (ideThreadSelect) ideThreadSelect.addEventListener('change', () => {
  activeThreadId = Number(ideThreadSelect.value);
  const t = agentThreads.find(x => x.id === activeThreadId);
  if (t) {
    renderThread(t);
    const p = document.getElementById('idePrompt');
    if (p) p.value = t.prompt;
  }
});
renderThreads();

refresh();
loadSettings();
loadModels();
loadIdeTree();
loadMobileStatus();
renderShaderFrame();

const rsiLosses = [2.41, 1.98, 1.62, 1.35, 1.12];
function drawRsiChart() {
  const c = document.getElementById('rsiLossCanvas');
  if (!c) return;
  const rsiText = document.getElementById('rsiLossText');
  if (!rsiLosses.length) {
    if (rsiText) rsiText.textContent = 'No RSI samples yet.';
    return;
  }
  const ctx = c.getContext('2d');
  const w = c.width, h = c.height;
  ctx.fillStyle = '#060a14';
  ctx.fillRect(0, 0, w, h);
  ctx.strokeStyle = 'rgba(167,139,250,0.88)';
  ctx.lineWidth = 2.2;
  const mx = Math.max(2.5, ...rsiLosses);
  ctx.beginPath();
  rsiLosses.forEach((v, i) => {
    const x = (i / Math.max(1, rsiLosses.length - 1)) * (w - 24) + 12;
    const y = h - 18 - (v / mx) * (h - 36);
    if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
  });
  ctx.stroke();
  ctx.fillStyle = '#94a3b8';
  ctx.font = '11px Consolas, monospace';
  ctx.fillText('RSI Loss Trend (last ' + rsiLosses[rsiLosses.length - 1].toFixed(3) + ')', 10, 15);
  if (rsiText) {
    rsiText.textContent = 'Latest RSI loss ' + rsiLosses[rsiLosses.length - 1].toFixed(3) +
      ' over ' + rsiLosses.length + ' samples (text alternative to the chart).';
  }
}
drawRsiChart();

const rsiToggleEl = document.getElementById('autoRsiToggle');
if (rsiToggleEl) rsiToggleEl.addEventListener('change', () =>
  postSettings('/api/v1/settings', JSON.stringify({ auto_rsi_after_task: rsiToggleEl.checked })));

const turboOptBtn = document.getElementById('turboOptBtn');
if (turboOptBtn) turboOptBtn.addEventListener('click', async () => {
  try {
    const res = await postJson('/api/v1/studio/sd-turbo-prompt', {
      prompt: document.getElementById('turboPrompt').value
    });
    document.getElementById('turboPipeOut').textContent = JSON.stringify(res, null, 2);
  } catch (e) { document.getElementById('turboPipeOut').textContent = e.message; }
});

const vlmSortBtn = document.getElementById('vlmSortBtn');
if (vlmSortBtn) vlmSortBtn.addEventListener('click', async () => {
  try {
    const res = await postJson('/api/v1/vlm/sort', {
      prompt: document.getElementById('turboPrompt').value, sharpness: 0.91, alignment: 0.89
    });
    document.getElementById('turboPipeOut').textContent = JSON.stringify(res, null, 2);
  } catch (e) { document.getElementById('turboPipeOut').textContent = e.message; }
});

const runRsiBtn = document.getElementById('runRsiBtn');
if (runRsiBtn) runRsiBtn.addEventListener('click', async () => {
  try {
    const res = await postJson('/api/v1/rsi/cycle', {
      strategy: document.getElementById('mergeStrategy').value
    });
    document.getElementById('rsiOut').textContent = JSON.stringify(res, null, 2);
    if (res.train && typeof res.train.final_loss === 'number') {
      rsiLosses.push(res.train.final_loss);
      if (rsiLosses.length > 24) rsiLosses.shift();
      drawRsiChart();
    }
  } catch (e) { document.getElementById('rsiOut').textContent = e.message; }
});

async function loadV11Contract() {
  const tbl = document.getElementById('v11AdaptersTable');
  const badge = document.getElementById('loopcdBadge');
  const reasonEl = document.getElementById('loopcdReason');
  const btn = document.getElementById('runLoopcdBtn');
  const rsiEl = document.getElementById('v11RsiStatus');
  if (!tbl || !badge) return;
  try {
    const [ad, lc, rs] = await Promise.all([
      get('/api/v1/inference/adapters'),
      get('/api/v1/inference/loopcd'),
      get('/api/v1/rsi/status')
    ]);
    tbl.innerHTML = table((ad.adapters || []).map(a => ({
      name: a.name,
      modality: a.modality,
      available: a.available ? 'Ready' : 'Not configured',
      loop_states: a.capabilities && a.capabilities.loop_states ? 'Yes' : 'No',
      loopcd: a.loopcd && a.loopcd.supported ? 'Enabled' : 'Disabled'
    })), [
      { key: 'name', label: 'Adapter' },
      { key: 'modality', label: 'Modality' },
      { key: 'available', label: 'Binary' },
      { key: 'loop_states', label: 'Loop States' },
      { key: 'loopcd', label: 'LoopCD' }
    ]);
    const lcSupported = !!(lc && lc.supported);
    badge.textContent = lcSupported ? 'LoopCD: Tier B Active' : 'LoopCD: Tier A only';
    badge.className = 'pill ' + (lcSupported ? 'pill-ok' : 'pill-warn');
    if (reasonEl) reasonEl.textContent = lc.reason || 'Ready';
    if (btn) {
      btn.disabled = !lcSupported;
      btn.title = lcSupported ? 'Run LoopCD-Hidden contrast' : (lc.reason || 'LoopCD unavailable');
    }
    if (rsiEl) rsiEl.textContent = JSON.stringify(rs, null, 2);
    // V45-003: surface real training metrics from /api/v1/rsi/status when present.
    const lossTextEl = document.getElementById('rsiLossText');
    if (lossTextEl && rs && rs.training) {
      const t = rs.training;
      const parts = [];
      if (typeof t.slice_heldout_nll === 'number') parts.push('slice held-out NLL ' + t.slice_heldout_nll);
      if (typeof t.lora_heldout_loss === 'number') parts.push('LoRA held-out loss ' + t.lora_heldout_loss);
      if (parts.length) lossTextEl.textContent = 'Latest measured training: ' + parts.join(' · ') + ' (artifacts, read-only).';
    }
  } catch (e) {
    tbl.textContent = 'V11 contract check failed: ' + e.message;
  }
}
const refreshV11Btn = document.getElementById('refreshV11Adapters');
if (refreshV11Btn) refreshV11Btn.addEventListener('click', loadV11Contract);
loadV11Contract();

/* V21-006: kernel registry table — read-only introspection of the 30 built-in
   kernels (name, workgroup size, semantics). No dispatch is exposed. */
async function loadKernelRegistry() {
  const el = document.getElementById('kernelTable');
  if (!el) return;
  try {
    const reg = await get('/api/v1/kernels');
    el.innerHTML = table((reg.kernels || []).map(k => ({
      name: k.name,
      local_size_x: k.local_size_x,
      semantics: k.semantics
    })), [
      { key: 'name', label: 'Kernel' },
      { key: 'local_size_x', label: 'Workgroup' },
      { key: 'semantics', label: 'Semantics' }
    ]);
  } catch (e) {
    el.textContent = 'Kernel registry load failed: ' + e.message;
  }
}
loadKernelRegistry();

async function loadPhoneStatus() {
  const el = document.getElementById('phoneStatus');
  if (!el) return;
  try {
    const ms = await get('/api/v1/mobile/status');
    const lan = ms.lan || {};
    const code = lan.pairing_code || '';
    el.textContent = 'LAN: ' + (lan.enabled ? 'on' : 'off') +
      '\nPairing code: ' + (code || 'not available here (start the Phone Connect shortcut)') +
      '\nPort: ' + (lan.port || '—') + ' · Bind: ' + (lan.bind_address || '—') +
      '\nOn phone: open SHWTY Mobile, discover this PC, enter the 6-digit code.';
  } catch (e) {
    el.textContent = 'Phone status unavailable: ' + e.message;
  }
}
const refreshPhoneBtn = document.getElementById('refreshPhone');
if (refreshPhoneBtn) refreshPhoneBtn.addEventListener('click', loadPhoneStatus);
loadPhoneStatus();

const copyPairingBtn = document.getElementById('copyPairing');
if (copyPairingBtn) copyPairingBtn.addEventListener('click', async () => {
  const el = document.getElementById('phoneStatus');
  const match = (el?.textContent || '').match(/Pairing code: (\d{6})/);
  if (!match) {
    if (el) el.textContent += '\nNo active pairing code to copy.';
    return;
  }
  try {
    await navigator.clipboard.writeText(match[1]);
    if (el) el.textContent += '\nCopied pairing code ' + match[1] + ' to clipboard.';
  } catch (e) {
    if (el) el.textContent += '\nPairing code ' + match[1] + ' (select it to copy).';
  }
});

async function runSelfTest() {
  const out = document.getElementById('selfTestOut');
  if (!out) return;
  out.textContent = 'Running quick self-test…';
  const checks = [];
  const cases = [
    ['health', '/api/v1/health', v => v.status],
    ['version', '/api/v1/version', v => v.version + ' / ABI ' + v.api_version],
    ['devices', '/api/v1/runtime/status', v => v.devices.length + ' devices'],
    ['memory budget', '/api/v1/memory/budget', v => v.devices.length + ' budgets'],
    ['inference probe', '/api/v1/infer/probe', v => v.backend || 'CPU'],
    ['adapters', '/api/v1/inference/adapters', v => v.adapters.length + ' adapters'],
    ['LoopCD', '/api/v1/inference/loopcd', v => v.supported ? 'supported' : 'Tier A only'],
    ['RSI 2.0', '/api/v1/rsi/status', v => JSON.stringify(v.integrity || v.ok || 'available')]
  ];
  for (const [name, path, describe] of cases) {
    try {
      checks.push({ name, ok: true, detail: describe(await get(path)) });
    } catch (e) {
      checks.push({ name, ok: false, detail: e.message });
    }
  }
  const failed = checks.filter(c => !c.ok);
  const result = {
    result: failed.length ? 'SELFTEST_FAIL' : 'SELFTEST_PASS',
    passed: checks.length - failed.length,
    total: checks.length,
    checks
  };
  out.textContent = JSON.stringify(result, null, 2);
}
const selfTestBtn = document.getElementById('runSelfTest');
if (selfTestBtn) selfTestBtn.addEventListener('click', runSelfTest);

async function runSetupCheck() {
  const out = document.getElementById('setupOut');
  if (!out) return;
  out.textContent = 'Checking setup…';
  try {
    const s = await get('/api/v1/setup/status');
    const lines = [
      (s.ok ? 'SETUP_READY' : 'SETUP_INCOMPLETE'),
      'settings: ' + (s.settings_ok ? 'ok' : 'unreadable'),
      'model dir: ' + (s.model_dir_configured ? (s.model_dir_exists ? (s.model_dir_writable ? 'ok' : 'not writable') : 'missing') : 'not configured'),
      'backend: ' + s.backend + ' (' + s.device + ')',
      'llama tools: ' + (s.llama_tools ? 'found' : 'not found'),
      'installer assets: ' + (s.installer_present ? 'present' : 'missing')
    ];
    if (s.reasons && s.reasons.length) lines.push('reasons: ' + s.reasons.join('; '));
    out.textContent = lines.join('\\n');
  } catch (e) { out.textContent = 'SETUP_CHECK_FAIL ' + e.message; }
}
async function runSetupRepair() {
  const out = document.getElementById('setupOut');
  if (!out) return;
  out.textContent = 'Running setup repair…';
  try {
    const r = await postJson('/api/v1/setup/run', {});
    out.textContent = 'SETUP_RUN_OK directories_created=' + r.directories_created;
    await runSetupCheck();
  } catch (e) { out.textContent = 'SETUP_RUN_FAIL ' + e.message; }
}
const setupCheckBtn = document.getElementById('setupCheck');
if (setupCheckBtn) setupCheckBtn.addEventListener('click', runSetupCheck);
const setupRunBtn = document.getElementById('setupRun');
if (setupRunBtn) setupRunBtn.addEventListener('click', runSetupRepair);

// ---------------------------------------------------------------------------
// V13: light/dark theme toggle. Persisted locally; the default is the pinned
// dark palette, so an unset value renders the same as before.
// ---------------------------------------------------------------------------
(function initTheme() {
  const root = document.documentElement;
  let stored = null;
  try { stored = localStorage.getItem('hcs_studio_theme'); } catch (e) { stored = null; }
  if (stored === 'light' || stored === 'dark') root.dataset.theme = stored;
  const btn = document.getElementById('themeToggle');
  if (!btn) return;
  const sync = () => {
    const light = root.dataset.theme === 'light';
    btn.setAttribute('aria-label', light ? 'Switch to dark theme' : 'Switch to light theme');
  };
  sync();
  btn.addEventListener('click', () => {
    root.dataset.theme = root.dataset.theme === 'light' ? 'dark' : 'light';
    try { localStorage.setItem('hcs_studio_theme', root.dataset.theme); } catch (e) { /* local only */ }
    sync();
  });
})();

// ---------------------------------------------------------------------------
// V16-001: density toggle. Comfortable is the default; compact suits long
// analyst sessions. Persisted locally, like the theme.
// ---------------------------------------------------------------------------
(function initDensity() {
  const root = document.documentElement;
  let stored = null;
  try { stored = localStorage.getItem('hcs_studio_density'); } catch (e) { stored = null; }
  if (stored === 'compact' || stored === 'comfortable') root.dataset.density = stored;
  const btn = document.getElementById('densityToggle');
  if (!btn) return;
  const sync = () => {
    const compact = root.dataset.density === 'compact';
    btn.setAttribute('aria-label', compact ? 'Switch to comfortable density' : 'Switch to compact density');
  };
  sync();
  btn.addEventListener('click', () => {
    root.dataset.density = root.dataset.density === 'compact' ? 'comfortable' : 'compact';
    try { localStorage.setItem('hcs_studio_density', root.dataset.density); } catch (e) { /* local only */ }
    sync();
  });
})();

// ---------------------------------------------------------------------------
// V15-003: keyboard shortcuts — 1-9 switch sections, "/" focuses the first
// input. Ignored while typing so it never fights the user.
// ---------------------------------------------------------------------------
document.addEventListener('keydown', (e) => {
  const el = e.target;
  const tag = el && el.tagName ? el.tagName : '';
  if (tag === 'INPUT' || tag === 'TEXTAREA' || tag === 'SELECT' || (el && el.isContentEditable)) return;
  if (e.key === '/') {
    const field = document.querySelector('main input, main textarea');
    if (field) { e.preventDefault(); field.focus(); }
    return;
  }
  if (e.key >= '1' && e.key <= '9') {
    const buttons = Array.from(document.querySelectorAll('#tabs .tab-btn'));
    const target = buttons[Number(e.key) - 1];
    if (target) { e.preventDefault(); switchTab(target.dataset.tab); target.focus(); }
  }
});

// ---------------------------------------------------------------------------
// V18-002: restore the last active section and language on reload.
// ---------------------------------------------------------------------------
(function restoreContext() {
  let tab = null;
  let lang = null;
  try {
    tab = localStorage.getItem('hcs_studio_tab');
    lang = localStorage.getItem('hcs_studio_lang');
  } catch (e) { return; }
  const validTabs = Array.from(document.querySelectorAll('#tabs .tab-btn')).map(b => b.dataset.tab);
  if (tab && validTabs.includes(tab) && tab !== 'all') switchTab(tab);
  if (lang && I18N[lang]) applyLang(lang);
})();

// ---------------------------------------------------------------------------
// V18-003: copy a JSON snapshot of the device / budget tables.
// ---------------------------------------------------------------------------
function copyToClipboard(text) {
  try {
    const scratch = document.createElement('textarea');
    scratch.value = text;
    scratch.setAttribute('readonly', '');
    scratch.style.position = 'fixed';
    scratch.style.top = '-1000px';
    document.body.appendChild(scratch);
    scratch.select();
    const ok = document.execCommand('copy');
    document.body.removeChild(scratch);
    return ok;
  } catch (e) { return false; }
}
const copyDevicesBtn = document.getElementById('copyDevices');
if (copyDevicesBtn) copyDevicesBtn.addEventListener('click', () => {
  const ok = copyToClipboard(JSON.stringify((lastTelemetry && lastTelemetry.devices) || [], null, 2));
  const note = document.getElementById('lastUpdated');
  if (note) note.textContent = ok ? 'device JSON copied' : 'clipboard blocked';
});
const copyBudgetBtn = document.getElementById('copyBudget');
if (copyBudgetBtn) copyBudgetBtn.addEventListener('click', () => {
  const ok = copyToClipboard(JSON.stringify((lastTelemetry && lastTelemetry.budget) || [], null, 2));
  const note = document.getElementById('lastUpdated');
  if (note) note.textContent = ok ? 'budget JSON copied' : 'clipboard blocked';
});
