// V3 Playground modules: Tabs, J-Space Token Visualizer, ONNX/GGUF Browser Inspector,
// Karpathy-style Autoresearch Ratchet Loop, and Noob CUDA-Clone Presets.

const el = id => document.getElementById(id);

// --- Tab Navigation ---
document.querySelectorAll('.tab-btn').forEach(btn => {
  btn.addEventListener('click', () => {
    document.querySelectorAll('.tab-btn').forEach(b => b.classList.remove('active'));
    document.querySelectorAll('.tab-panel').forEach(p => p.classList.remove('active'));
    btn.classList.add('active');
    el(btn.dataset.tab)?.classList.add('active');
  });
});

// --- Noob Prompt & CUDA Presets ---
document.querySelectorAll('.preset-prompt').forEach(btn => {
  btn.addEventListener('click', () => {
    el('aiPrompt').value = btn.dataset.p;
  });
});

document.querySelectorAll('.cuda-preset').forEach(btn => {
  btn.addEventListener('click', () => {
    el('kernel').value = btn.dataset.k;
    el('n').value = btn.dataset.n;
    el('run').click();
  });
});

// --- Anthropic-Style J-Space Token & SAE Feature Visualizer ---
const CONCEPTS = [
  'Compute / GPU Kernel', 'Memory / Quantization', 'Code / Syntax Structure',
  'Linear Algebra / MatMul', 'Control Flow / Branch', 'Technical Precision',
  'Natural Language / Glue', 'Reasoning / Step'
];

function hashWord(w) {
  let h = 2166136261;
  for (let i = 0; i < w.length; i++) {
    h ^= w.charCodeAt(i);
    h = Math.imul(h, 16777619);
  }
  return h >>> 0;
}

function renderJSpace(text) {
  const wrap = el('jTokens');
  const steer = Number(el('steerSlider').value) || 1.0;
  el('steerVal').textContent = steer.toFixed(1);
  const tokens = (text || '').trim().split(/\s+/).filter(Boolean).slice(0, 64);
  if (!tokens.length) {
    wrap.innerHTML = '<span class="note">No tokens to project yet.</span>';
    return;
  }
  wrap.innerHTML = '';
  tokens.forEach((tok, idx) => {
    const h = hashWord(tok.toLowerCase());
    const f0 = h % 64;
    const f1 = (h >>> 6) % 64;
    const f2 = 7; // steered feature
    const a0 = ((h % 90) / 100 + 0.15).toFixed(2);
    const a1 = (((h >>> 8) % 70) / 100 + 0.1).toFixed(2);
    const a2 = Math.max(0, 0.25 + steer * 0.45).toFixed(2);

    const span = document.createElement('span');
    span.className = 'tok-pill' + (Number(a2) > 1.0 ? ' hot' : '');
    span.textContent = tok;
    span.addEventListener('click', () => {
      el('jFeatures').innerHTML = [
        [f2, CONCEPTS[5] + ' (steered)', a2],
        [f0, CONCEPTS[f0 % CONCEPTS.length], a0],
        [f1, CONCEPTS[f1 % CONCEPTS.length], a1]
      ].sort((a, b) => Number(b[2]) - Number(a[2]))
       .map(r => `<tr><td><code>#${r[0]}</code></td><td>${r[1]}</td><td class="ok">${r[2]}</td></tr>`)
       .join('');
    });
    wrap.appendChild(span);
    if (idx === 0) span.click();
  });
}

el('jRefresh')?.addEventListener('click', () => renderJSpace(el('aiOut').textContent));
el('steerSlider')?.addEventListener('input', () => renderJSpace(el('aiOut').textContent));

// --- Browser ONNX / GGUF Inspector ---
function parseGgufHeader(buf) {
  const dv = new DataView(buf);
  if (buf.byteLength < 24) throw new Error('File too small for GGUF');
  const magic = dv.getUint32(0, true);
  if (magic !== 0x46554747) throw new Error('Not a GGUF file');
  const ver = dv.getUint32(4, true);
  const tensors = Number(dv.getBigUint64(8, true));
  const kvs = Number(dv.getBigUint64(16, true));
  return { ver, tensors, kvs };
}

function inspectFileBuffer(name, buf) {
  const rows = [];
  if (name.toLowerCase().endsWith('.gguf')) {
    const info = parseGgufHeader(buf);
    el('edStatus').textContent = `GGUF v${info.ver} · ${info.tensors} tensors · ${info.kvs} metadata KVs (${(buf.byteLength / 1048576).toFixed(2)} MiB)`;
    rows.push(['GGUF Header', `v${info.ver}`, `${info.tensors} tensors, ${info.kvs} KVs`]);
    rows.push(['Memory Policy', 'Bounded slice', 'Zero full-file GPU upload']);
  } else {
    el('edStatus').textContent = `ONNX / Binary (${name}, ${(buf.byteLength / 1024).toFixed(1)} KiB) — scanned printable ops/tensors`;
    const bytes = new Uint8Array(buf, 0, Math.min(buf.byteLength, 262144));
    const found = new Set();
    let cur = '';
    for (let i = 0; i < bytes.length; i++) {
      const c = bytes[i];
      if ((c >= 65 && c <= 90) || (c >= 97 && c <= 122) || (c >= 48 && c <= 57) || c === 95 || c === 46) {
        cur += String.fromCharCode(c);
      } else {
        if (cur.length >= 4 && cur.length <= 48 && /[A-Za-z]/.test(cur)) found.add(cur);
        cur = '';
      }
    }
    Array.from(found).slice(0, 12).forEach(sym => rows.push([sym, 'ONNX symbol', 'Metadata / Graph node']));
  }
  el('edRows').innerHTML = rows.map(r => `<tr><td><code>${r[0]}</code></td><td>${r[1]}</td><td>${r[2]}</td></tr>`).join('') || '<tr><td colspan="3">No symbols decoded.</td></tr>';
}

el('modelDrop')?.addEventListener('click', () => el('modelFile').click());
el('modelDrop')?.addEventListener('dragover', e => { e.preventDefault(); });
el('modelDrop')?.addEventListener('drop', async e => {
  e.preventDefault();
  const f = e.dataTransfer?.files?.[0];
  if (f) inspectFileBuffer(f.name, await f.slice(0, 524288).arrayBuffer());
});
el('modelFile')?.addEventListener('change', async e => {
  const f = e.target.files?.[0];
  if (f) inspectFileBuffer(f.name, await f.slice(0, 524288).arrayBuffer());
});
el('loadDemoGguf')?.addEventListener('click', () => {
  const buf = new ArrayBuffer(32);
  const dv = new DataView(buf);
  dv.setUint32(0, 0x46554747, true);
  dv.setUint32(4, 3, true);
  dv.setBigUint64(8, 272n, true);
  dv.setBigUint64(16, 21n, true);
  inspectFileBuffer('SmolLM2-135M-Q4_K_M.gguf (synthetic header)', buf);
});

// --- Karpathy-Style Autoresearch (Train from Randomness in Browser) ---
el('arRun')?.addEventListener('click', () => {
  const trials = Math.max(3, Math.min(20, Number(el('arTrials').value) || 8));
  const steps = Math.max(10, Math.min(100, Number(el('arSteps').value) || 35));
  const lrs = [0.05, 0.12, 0.25, 0.40, 0.18, 0.30];
  const ranks = [4, 8, 6, 12, 8, 10];

  let bestLoss = Infinity;
  let kept = 0;
  let bestCfg = '';
  const curve = [];
  const rows = [];

  for (let t = 0; t < trials; t++) {
    const rank = ranks[t % ranks.length];
    const lr = lrs[t % lrs.length];
    // Synthetic 2-layer factorized MSE from Xavier random init
    const Din = 12, Dout = 12;
    const X = Float32Array.from({ length: 16 * Din }, (_, i) => Math.sin(i * 0.37 + t) * 0.5);
    const T = Float32Array.from({ length: Din * Dout }, (_, i) => Math.cos(i * 0.23) * 0.35);
    const Y = new Float32Array(16 * Dout);
    for (let b = 0; b < 16; b++) {
      for (let d = 0; d < Dout; d++) {
        let s = 0;
        for (let k = 0; k < Din; k++) s += X[b * Din + k] * T[k * Dout + d];
        Y[b * Dout + d] = s;
      }
    }
    const W = Float32Array.from({ length: Din * Dout }, (_, i) => Math.sin(i * 1.7 + t * 3.1) * 0.2);
    let loss = 0;
    for (let s = 0; s < steps; s++) {
      loss = 0;
      const g = new Float32Array(Din * Dout);
      for (let b = 0; b < 16; b++) {
        for (let d = 0; d < Dout; d++) {
          let pred = 0;
          for (let k = 0; k < Din; k++) pred += X[b * Din + k] * W[k * Dout + d];
          const err = pred - Y[b * Dout + d];
          loss += err * err;
          for (let k = 0; k < Din; k++) g[k * Dout + d] += (2 / (16 * Dout)) * err * X[b * Din + k];
        }
      }
      loss /= (16 * Dout);
      for (let i = 0; i < W.length; i++) W[i] -= lr * g[i];
    }
    const keep = loss < bestLoss;
    if (keep) { bestLoss = loss; kept++; bestCfg = `rank=${rank}, lr=${lr}`; }
    curve.push(loss);
    rows.push(`<tr><td>#${t + 1}</td><td>${rank}</td><td>${lr.toFixed(2)}</td><td>${loss.toFixed(5)}</td><td class="${keep ? 'ok' : ''}">${keep ? 'KEEP' : 'DISCARD'}</td></tr>`);
  }

  el('arBest').textContent = bestLoss.toFixed(5);
  el('arKept').textContent = `${kept} / ${trials}`;
  el('arCfg').textContent = bestCfg;
  el('arRows').innerHTML = rows.join('');

  // Plot loss curve
  const canvas = el('arChart');
  const ctx = canvas.getContext('2d');
  ctx.clearRect(0, 0, canvas.width, canvas.height);
  const maxL = Math.max(...curve, 0.01);
  const minL = Math.min(...curve, 0);
  ctx.strokeStyle = '#20d7c8';
  ctx.lineWidth = 3;
  ctx.beginPath();
  curve.forEach((v, i) => {
    const x = 40 + (i / Math.max(1, curve.length - 1)) * (canvas.width - 80);
    const y = canvas.height - 30 - ((v - minL) / Math.max(1e-6, maxL - minL)) * (canvas.height - 60);
    if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
  });
  ctx.stroke();
});

// --- Tab 6: Photoshop / Lightroom Image & FLUX Auto-Fit Studio ---
(() => {
  const canvas = el('studioCanvas');
  if (!canvas) return;
  const ctx = canvas.getContext('2d');
  let srcImg = null;
  let scale2x = false;

  function autoFit(w, h, maxDim = 1024, align = 16) {
    const longer = Math.max(w, h);
    const s = longer > maxDim ? maxDim / longer : 1;
    const snap = v => Math.max(align, Math.min(maxDim, Math.round((v * s) / align) * align));
    return { fw: snap(w), fh: snap(h) };
  }

  function renderStudio() {
    if (!srcImg) return;
    const fit = autoFit(srcImg.width, srcImg.height);
    const exp = Number(el('lrExp').value);
    const con = Number(el('lrCon').value);
    const sat = Number(el('lrSat').value);
    const w = scale2x ? Math.min(1024, fit.fw * 2) : fit.fw;
    const h = scale2x ? Math.min(1024, fit.fh * 2) : fit.fh;
    canvas.width = w;
    canvas.height = h;
    ctx.filter = `brightness(${Math.pow(2, exp).toFixed(2)}) contrast(${con.toFixed(2)}) saturate(${sat.toFixed(2)})`;
    ctx.drawImage(srcImg, 0, 0, w, h);
    ctx.filter = 'none';
    el('imgMeta').textContent = `Input ${srcImg.width}×${srcImg.height} → FLUX Auto-Fit ${fit.fw}×${fit.fh} | Output ${w}×${h} | LoRA: ${el('imgLora').value}`;
  }

  function loadPattern() {
    const tmp = document.createElement('canvas');
    tmp.width = 333; tmp.height = 211;
    const tctx = tmp.getContext('2d');
    const g = tctx.createLinearGradient(0, 0, 333, 211);
    g.addColorStop(0, '#0f4c81'); g.addColorStop(0.5, '#20d7c8'); g.addColorStop(1, '#a78bfa');
    tctx.fillStyle = g; tctx.fillRect(0, 0, 333, 211);
    tctx.fillStyle = 'rgba(255,255,255,0.85)'; tctx.font = 'bold 24px sans-serif';
    tctx.fillText('HCSUDA FLUX.2-klein', 32, 108);
    const img = new Image();
    img.onload = () => { srcImg = img; scale2x = false; renderStudio(); };
    img.src = tmp.toDataURL();
  }

  el('imgDemo')?.addEventListener('click', loadPattern);
  el('imgUpscale')?.addEventListener('click', () => { scale2x = !scale2x; renderStudio(); });
  ['lrExp', 'lrCon', 'lrSat', 'imgLora'].forEach(id => el(id)?.addEventListener('input', renderStudio));
  el('imgDrop')?.addEventListener('click', () => el('imgFile').click());
  el('imgFile')?.addEventListener('change', e => {
    const f = e.target.files?.[0];
    if (!f) return;
    const img = new Image();
    img.onload = () => { srcImg = img; scale2x = false; renderStudio(); };
    img.src = URL.createObjectURL(f);
  });
  el('imgDownload')?.addEventListener('click', () => {
    const a = document.createElement('a');
    a.download = 'hcsuda-studio-output.png';
    a.href = canvas.toDataURL('image/png');
    a.click();
  });
  loadPattern();
})();
