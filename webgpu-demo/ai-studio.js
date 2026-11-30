// Browser AI Studio (Transformers.js WebGPU/WASM) + Live Q8_0/Q4_0 Dequantize Lab.
// Truthful scope: measures real browser WebGPU & JS/WASM performance without fabricated data.

const el = id => document.getElementById(id);

// Probe WebGPU pill on startup
(async () => {
  const pill = el('pillGpu');
  const dot = el('dotGpu');
  if (!navigator.gpu) {
    pill.textContent = 'WebGPU: unavailable (WASM fallback)';
    dot.className = 'dot err';
    return;
  }
  try {
    const adapter = await navigator.gpu.requestAdapter();
    if (!adapter) {
      pill.textContent = 'WebGPU: no adapter';
      dot.className = 'dot err';
      return;
    }
    const info = adapter.info || {};
    const name = info.description || info.architecture || info.vendor || 'GPU ready';
    pill.textContent = `WebGPU: ${name}`;
    dot.className = 'dot ok';
  } catch {
    pill.textContent = 'WebGPU: blocked';
    dot.className = 'dot err';
  }
})();

// --- Live Q8_0 / Q4_0 Dequantize Lab ---
function f32ToF16Bits(v) {
  const buf = new ArrayBuffer(4);
  const f32 = new Float32Array(buf);
  const u32 = new Uint32Array(buf);
  f32[0] = v;
  const x = u32[0];
  const sign = (x >>> 16) & 0x8000;
  const mant = x & 0x007fffff;
  const exp = ((x >>> 23) & 0xff) - 127 + 15;
  if (exp <= 0) return sign;
  if (exp >= 31) return sign | 0x7c00;
  return sign | (exp << 10) | (mant >>> 13);
}

function f16BitsToF32(h) {
  const sign = (h & 0x8000) << 16;
  const exp = (h >>> 10) & 0x1f;
  const mant = h & 0x03ff;
  let out = 0;
  if (exp === 0) {
    out = sign;
  } else if (exp === 31) {
    out = sign | 0x7f800000 | (mant << 13);
  } else {
    out = sign | ((exp + 112) << 23) | (mant << 13);
  }
  const buf = new ArrayBuffer(4);
  new Uint32Array(buf)[0] = out;
  return new Float32Array(buf)[0];
}

function buildQuantizedTestBlocks(n, fmt) {
  const blocks = n / 32;
  if (fmt === 'q8_0') {
    const u32Words = blocks * 9; // pad 34B to 36B (9 u32) for clean WGSL u32 indexing
    const buf = new Uint8Array(u32Words * 4);
    const dv = new DataView(buf.buffer);
    for (let b = 0; b < blocks; b++) {
      const off = b * 36;
      const scale = 0.015 + (b % 7) * 0.002;
      dv.setUint16(off, f32ToF16Bits(scale), true);
      for (let i = 0; i < 32; i++) {
        buf[off + 2 + i] = ((i * 7 + b) % 255) - 127 & 0xff;
      }
    }
    return { bytes: buf, strideBytes: 36, ratio: '3.76×' };
  }
  const u32Words = blocks * 5; // pad 18B to 20B (5 u32)
  const buf = new Uint8Array(u32Words * 4);
  const dv = new DataView(buf.buffer);
  for (let b = 0; b < blocks; b++) {
    const off = b * 20;
    const scale = 0.05 + (b % 5) * 0.01;
    dv.setUint16(off, f32ToF16Bits(scale), true);
    for (let j = 0; j < 16; j++) {
      const q0 = (j + b) & 15;
      const q1 = (15 - j + b) & 15;
      buf[off + 2 + j] = q0 | (q1 << 4);
    }
  }
  return { bytes: buf, strideBytes: 20, ratio: '7.11×' };
}

function dequantCpu(buf, n, fmt) {
  const out = new Float32Array(n);
  const blocks = n / 32;
  const dv = new DataView(buf.buffer);
  if (fmt === 'q8_0') {
    for (let b = 0; b < blocks; b++) {
      const off = b * 36;
      const d = f16BitsToF32(dv.getUint16(off, true));
      for (let i = 0; i < 32; i++) {
        out[b * 32 + i] = dv.getInt8(off + 2 + i) * d;
      }
    }
  } else {
    for (let b = 0; b < blocks; b++) {
      const off = b * 20;
      const d = f16BitsToF32(dv.getUint16(off, true));
      for (let j = 0; j < 16; j++) {
        const p = buf[off + 2 + j];
        out[b * 32 + j] = ((p & 15) - 8) * d;
        out[b * 32 + j + 16] = ((p >>> 4) - 8) * d;
      }
    }
  }
  return out;
}

async function dequantWebGpu(buf, n, fmt) {
  if (!navigator.gpu) return null;
  const adapter = await navigator.gpu.requestAdapter();
  if (!adapter) return null;
  const device = await adapter.requestDevice();
  const blocks = n / 32;

  const wgsl = fmt === 'q8_0' ? `
    @group(0) @binding(0) var<storage, read> src: array<u32>;
    @group(0) @binding(1) var<storage, read_write> dst: array<f32>;
    fn f16_to_f32(h: u32) -> f32 {
      let s = (h & 0x8000u) << 16u;
      let e = (h >> 10u) & 0x1fu;
      let m = h & 0x3ffu;
      if (e == 0u) { return bitcast<f32>(s); }
      return bitcast<f32>(s | ((e + 112u) << 23u) | (m << 13u));
    }
    @compute @workgroup_size(64)
    fn main(@builtin(global_invocation_id) gid: vec3<u32>) {
      let b = gid.x;
      if (b >= ${blocks}u) { return; }
      let base = b * 9u;
      let d = f16_to_f32(src[base] & 0xffffu);
      for (var i = 0u; i < 32u; i = i + 1u) {
        let byteIdx = 2u + i;
        let word = src[base + (byteIdx >> 2u)];
        let raw = (word >> ((byteIdx & 3u) * 8u)) & 0xffu;
        let signed = select(i32(raw), i32(raw) - 256, raw >= 128u);
        dst[b * 32u + i] = f32(signed) * d;
      }
    }` : `
    @group(0) @binding(0) var<storage, read> src: array<u32>;
    @group(0) @binding(1) var<storage, read_write> dst: array<f32>;
    fn f16_to_f32(h: u32) -> f32 {
      let s = (h & 0x8000u) << 16u;
      let e = (h >> 10u) & 0x1fu;
      let m = h & 0x3ffu;
      if (e == 0u) { return bitcast<f32>(s); }
      return bitcast<f32>(s | ((e + 112u) << 23u) | (m << 13u));
    }
    @compute @workgroup_size(64)
    fn main(@builtin(global_invocation_id) gid: vec3<u32>) {
      let b = gid.x;
      if (b >= ${blocks}u) { return; }
      let base = b * 5u;
      let d = f16_to_f32(src[base] & 0xffffu);
      for (var j = 0u; j < 16u; j = j + 1u) {
        let byteIdx = 2u + j;
        let word = src[base + (byteIdx >> 2u)];
        let p = (word >> ((byteIdx & 3u) * 8u)) & 0xffu;
        dst[b * 32u + j] = f32(i32(p & 15u) - 8) * d;
        dst[b * 32u + j + 16u] = f32(i32(p >> 4u) - 8) * d;
      }
    }`;

  const srcBuf = device.createBuffer({
    size: buf.byteLength,
    usage: GPUBufferUsage.STORAGE | GPUBufferUsage.COPY_DST
  });
  const dstBytes = n * 4;
  const dstBuf = device.createBuffer({
    size: dstBytes,
    usage: GPUBufferUsage.STORAGE | GPUBufferUsage.COPY_SRC
  });
  const readBuf = device.createBuffer({
    size: dstBytes,
    usage: GPUBufferUsage.MAP_READ | GPUBufferUsage.COPY_DST
  });

  device.queue.writeBuffer(srcBuf, 0, buf);
  const pipe = device.createComputePipeline({
    layout: 'auto',
    compute: { module: device.createShaderModule({ code: wgsl }), entryPoint: 'main' }
  });
  const bg = device.createBindGroup({
    layout: pipe.getBindGroupLayout(0),
    entries: [
      { binding: 0, resource: { buffer: srcBuf } },
      { binding: 1, resource: { buffer: dstBuf } }
    ]
  });

  const t0 = performance.now();
  const enc = device.createCommandEncoder();
  const pass = enc.beginComputePass();
  pass.setPipeline(pipe);
  pass.setBindGroup(0, bg);
  pass.dispatchWorkgroups(Math.ceil(blocks / 64));
  pass.end();
  enc.copyBufferToBuffer(dstBuf, 0, readBuf, 0, dstBytes);
  device.queue.submit([enc.finish()]);
  await readBuf.mapAsync(GPUMapMode.READ);
  const out = new Float32Array(readBuf.getMappedRange().slice(0));
  readBuf.unmap();
  const elapsed = performance.now() - t0;

  srcBuf.destroy(); dstBuf.destroy(); readBuf.destroy();
  return { out, elapsed };
}

el('qRun')?.addEventListener('click', async () => {
  const fmt = el('qFmt').value;
  let n = Math.max(1024, Math.min(1048576, Math.floor(Number(el('qCount').value) / 32) * 32));
  el('qCount').value = n;
  el('qStatus').textContent = `Running ${fmt.toUpperCase()} dequantize on ${n.toLocaleString()} weights…`;

  const { bytes, ratio } = buildQuantizedTestBlocks(n, fmt);
  el('qKpiRatio').textContent = ratio;

  const tCpu0 = performance.now();
  const cpuOut = dequantCpu(bytes, n, fmt);
  const cpuMs = performance.now() - tCpu0;
  el('qKpiCpu').textContent = `${cpuMs.toFixed(2)} ms`;

  const gpuRes = await dequantWebGpu(bytes, n, fmt);
  if (!gpuRes) {
    el('qKpiGpu').textContent = 'N/A';
    el('qKpiErr').textContent = 'CPU only';
    el('qStatus').textContent = 'WebGPU unavailable; CPU dequantize completed.';
    return;
  }

  let maxErr = 0;
  for (let i = 0; i < n; i++) {
    const d = Math.abs(gpuRes.out[i] - cpuOut[i]);
    if (d > maxErr) maxErr = d;
  }
  el('qKpiGpu').textContent = `${gpuRes.elapsed.toFixed(2)} ms`;
  el('qKpiErr').textContent = maxErr.toExponential(1);
  el('qStatus').textContent = `Verified ${n.toLocaleString()} weights (${fmt.toUpperCase()} → FP32) with max error ${maxErr.toExponential(2)}.`;
});

// --- Browser AI Studio (Transformers.js v3 WebGPU/WASM) ---
let aiGenerator = null;
let loadedModelId = null;
let activeAiDevice = null;

el('aiLoad')?.addEventListener('click', async () => {
  const modelId = el('aiModel').value;
  const reqDev = el('aiDevice').value;
  const useDevice = reqDev === 'auto' ? (navigator.gpu ? 'webgpu' : 'wasm') : reqDev;

  el('aiLoad').disabled = true;
  el('aiRun').disabled = true;
  el('aiProg').style.display = 'block';
  el('aiProg').value = 0;
  el('dotAi').className = 'dot';
  el('pillAi').textContent = `Browser AI: loading (${useDevice})…`;
  el('aiStatus').textContent = `Loading ${modelId} on ${useDevice.toUpperCase()}…`;

  try {
    const { pipeline } = await import('https://cdn.jsdelivr.net/npm/@huggingface/transformers@3.4.0');
    aiGenerator = await pipeline('text-generation', modelId, {
      device: useDevice,
      dtype: 'q4',
      progress_callback: info => {
        if (info.status === 'progress' && typeof info.progress === 'number') {
          el('aiProg').value = info.progress;
          el('aiStatus').textContent = `Downloading ${info.file || 'weights'}: ${info.progress.toFixed(0)}%`;
        }
      }
    });
    loadedModelId = modelId;
    activeAiDevice = useDevice;
    el('aiKpiDev').textContent = useDevice.toUpperCase();
    el('dotAi').className = 'dot ok';
    el('pillAi').textContent = `Browser AI: ${useDevice.toUpperCase()} ready`;
    el('aiStatus').textContent = `Ready: ${modelId} on ${useDevice.toUpperCase()}.`;
    el('aiRun').disabled = false;
  } catch (err) {
    el('dotAi').className = 'dot err';
    el('pillAi').textContent = 'Browser AI: error';
    el('aiStatus').textContent = `Load failed: ${err?.message || err}`;
  } finally {
    el('aiLoad').disabled = false;
    el('aiProg').style.display = 'none';
  }
});

el('aiRun')?.addEventListener('click', async () => {
  if (!aiGenerator) return;
  const prompt = el('aiPrompt').value.trim();
  const maxNew = Math.max(8, Math.min(256, Number(el('aiMaxTok').value) || 48));
  el('aiRun').disabled = true;
  el('aiOut').textContent = 'Generating…';
  el('aiStatus').textContent = `Running ${loadedModelId} on ${activeAiDevice.toUpperCase()}…`;

  const t0 = performance.now();
  try {
    const messages = [{ role: 'user', content: prompt }];
    const out = await aiGenerator(messages, { max_new_tokens: maxNew, do_sample: false });
    const dtSec = Math.max(0.001, (performance.now() - t0) / 1000);
    const gen = out?.[0]?.generated_text;
    const reply = Array.isArray(gen) ? (gen[gen.length - 1]?.content || '') : String(gen || '');
    const approxTokens = Math.max(1, Math.round(reply.split(/\s+/).length * 1.3));
    const tps = approxTokens / dtSec;

    el('aiOut').textContent = reply;
    el('aiKpiTok').textContent = `${approxTokens}`;
    el('aiKpiTps').textContent = `${tps.toFixed(1)} t/s`;
    el('aiStatus').textContent = `Done in ${dtSec.toFixed(2)} s (~${tps.toFixed(1)} tok/s on ${activeAiDevice.toUpperCase()}).`;
  } catch (err) {
    el('aiOut').textContent = `Generation error: ${err?.message || err}`;
  } finally {
    el('aiRun').disabled = false;
  }
});
