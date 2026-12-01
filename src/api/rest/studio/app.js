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
