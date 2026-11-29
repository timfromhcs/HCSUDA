// Node gate for every WASM CPU reference used by the browser demo.
import { readFile } from 'node:fs/promises';

const bytes = await readFile(new URL('./kernel.wasm', import.meta.url));
if (!WebAssembly.validate(bytes)) throw new Error('kernel.wasm is not valid WebAssembly');

async function load() {
  const { instance } = await WebAssembly.instantiate(bytes, {});
  return { exports: instance.exports, mem: new Float32Array(instance.exports.memory.buffer) };
}
function check(label, got, want, tol = 1e-4) {
  const diff = Math.abs(got - want);
  if (!(diff <= tol)) throw new Error(`${label}: got=${got} want=${want} diff=${diff}`);
}

// vecadd
{
  const { exports: e, mem } = await load();
  const n = 1001, alpha = 1.5;
  for (let i = 0; i < n; i++) { mem[i] = i * 0.25; mem[n + i] = 2; }
  e.hcs_vecadd_ref(n, 0, n * 4, n * 8, alpha);
  for (let i = 0; i < n; i++) check(`vecadd[${i}]`, mem[2 * n + i], i * 0.25 + alpha * 2);
}
// scale
{
  const { exports: e, mem } = await load();
  const n = 512, alpha = 0.5;
  for (let i = 0; i < n; i++) mem[i] = i - 100;
  e.hcs_scale_ref(n, 0, n * 4, alpha);
  for (let i = 0; i < n; i++) check(`scale[${i}]`, mem[n + i], (i - 100) * alpha);
}
// reduce
{
  const { exports: e, mem } = await load();
  const n = 1000, groups = 8, chunk = Math.ceil(n / groups);
  for (let i = 0; i < n; i++) mem[i] = 1;
  e.hcs_reduce_ref(n, 0, n * 4, groups);
  for (let g = 0; g < groups; g++) {
    const want = Math.min(n, (g + 1) * chunk) - g * chunk;
    check(`reduce[${g}]`, mem[n + g], want);
  }
}
// scan
{
  const { exports: e, mem } = await load();
  const n = 16, groups = 4, chunk = 4;
  for (let i = 0; i < n; i++) mem[i] = 2;
  e.hcs_scan_ref(n, 0, n * 4, groups);
  for (let i = 0; i < n; i++) check(`scan[${i}]`, mem[n + i], (i % chunk) * 2);
}
// histogram
{
  const { exports: e, mem } = await load();
  const n = 500, hOff = 2048;
  const u32 = new Uint32Array(instanceMemoryBuffer(e));
  for (let i = 0; i < n; i++) u32[i] = (i * 37) & 255;
  e.hcs_histogram_ref(n, 0, hOff);
  const expected = new Uint32Array(256);
  for (let i = 0; i < n; i++) expected[(i * 37) & 255]++;
  const actual = new Uint32Array(e.memory.buffer, hOff, 256);
  for (let b = 0; b < 256; b++) if (actual[b] !== expected[b]) throw new Error(`hist[${b}]`);
}
// matmul
{
  const { exports: e, mem } = await load();
  const m = 8, n = 8, k = 8, aOff = 0, bOff = 256, cOff = 512;
  for (let i = 0; i < m * k; i++) mem[aOff / 4 + i] = (i % 5) - 2;
  for (let i = 0; i < k * n; i++) mem[bOff / 4 + i] = (i % 3) - 1;
  e.hcs_matmul_ref(m, n, k, aOff, bOff, cOff);
  for (let r = 0; r < m; r++) for (let c = 0; c < n; c++) {
    let want = 0;
    for (let t = 0; t < k; t++) want += mem[aOff / 4 + r * k + t] * mem[bOff / 4 + t * n + c];
    check(`matmul[${r},${c}]`, mem[cOff / 4 + r * n + c], want, 1e-3);
  }
}
// fill and copy
{
  const { exports: e, mem } = await load();
  const n = 13, outOff = n * 4;
  for (let i = 0; i < n; i++) mem[i] = i * 0.5;
  e.hcs_fill_ref(n, outOff, 7.5);
  for (let i = 0; i < n; i++) check(`fill[${i}]`, mem[outOff / 4 + i], 7.5);
  e.hcs_copy_ref(n, 0, outOff);
  for (let i = 0; i < n; i++) check(`copy[${i}]`, mem[outOff / 4 + i], i * 0.5);
}
// binary vec sub/mul/div
{
  const { exports: e, mem } = await load();
  const n = 13, bOff = n * 4, cOff = bOff + n * 4;
  for (let i = 0; i < n; i++) { mem[i] = (i % 5) * 0.25; mem[bOff / 4 + i] = 1 + (i % 3) * 0.5; }
  for (let op = 1; op <= 3; op++) {
    e.hcs_binary_vec_ref(n, 0, bOff, cOff, op);
    for (let i = 0; i < n; i++) {
      const a = (i % 5) * 0.25, b = 1 + (i % 3) * 0.5;
      const want = op === 1 ? a - b : op === 2 ? a * b : a / b;
      check(`binary[${op}][${i}]`, mem[cOff / 4 + i], want);
    }
  }
}
// clamp
{
  const { exports: e, mem } = await load();
  const n = 21, outOff = n * 4;
  for (let i = 0; i < n; i++) mem[i] = (i % 17) - 8;
  e.hcs_clamp_ref(n, 0, outOff, -2.5, 3.5);
  for (let i = 0; i < n; i++) check(`clamp[${i}]`, mem[outOff / 4 + i], Math.max(-2.5, Math.min(3.5, i % 17 - 8)));
}
// reduce min
{
  const { exports: e, mem } = await load();
  const n = 13, groups = 4, outOff = n * 4;
  for (let i = 0; i < n; i++) mem[i] = (i % 17) - 8;
  e.hcs_reduce_min_ref(n, 0, outOff, groups);
  const chunk = Math.ceil(n / groups);
  for (let g = 0; g < groups; g++) {
    let want = 3.4028235e38;
    for (let i = g * chunk; i < Math.min(n, (g + 1) * chunk); i++) want = Math.min(want, i % 17 - 8);
    check(`reduce_min[${g}]`, mem[outOff / 4 + g], want);
  }
}
// reduce max
{
  const { exports: e, mem } = await load();
  const n = 13, groups = 4, outOff = n * 4;
  for (let i = 0; i < n; i++) mem[i] = (i % 17) - 8;
  e.hcs_reduce_max_ref(n, 0, outOff, groups);
  const chunk = Math.ceil(n / groups);
  for (let g = 0; g < groups; g++) {
    let want = -3.4028235e38;
    for (let i = g * chunk; i < Math.min(n, (g + 1) * chunk); i++) want = Math.max(want, i % 17 - 8);
    check(`reduce_max[${g}]`, mem[outOff / 4 + g], want);
  }
}
// dot
{
  const { exports: e, mem } = await load();
  const n = 13, groups = 4, aOff = 0, bOff = n * 4, outOff = bOff + n * 4;
  for (let i = 0; i < n; i++) { mem[aOff / 4 + i] = (i % 5) * 0.25; mem[bOff / 4 + i] = (i % 3) * 0.5; }
  e.hcs_dot_ref(n, aOff, bOff, outOff, groups);
  const chunk = Math.ceil(n / groups);
  for (let g = 0; g < groups; g++) {
    let want = 0;
    for (let i = g * chunk; i < Math.min(n, (g + 1) * chunk); i++) {
      want += (i % 5) * 0.25 * (i % 3) * 0.5;
    }
    check(`dot[${g}]`, mem[outOff / 4 + g], want);
  }
}
// gemm
{
  const { exports: e, mem } = await load();
  const m = 2, n = 3, k = 4, aOff = 0, bOff = m * k * 4;
  const cOff = bOff + k * n * 4;
  for (let i = 0; i < m * k; i++) mem[aOff / 4 + i] = (i % 5) * 0.25;
  for (let i = 0; i < k * n; i++) mem[bOff / 4 + i] = (i % 3) * 0.5;
  for (let i = 0; i < m * n; i++) mem[cOff / 4 + i] = 100;
  e.hcs_gemm_ref(m, n, k, aOff, bOff, cOff, 2.0, 0.0);
  for (let r = 0; r < m; r++) {
    for (let c = 0; c < n; c++) {
      let sum = 0;
      for (let t = 0; t < k; t++) {
        sum += ((r * k + t) % 5) * 0.25 * ((t * n + c) % 3) * 0.5;
      }
      check(`gemm[${r},${c}]`, mem[cOff / 4 + r * n + c], 2.0 * sum);
    }
  }
}
// matvec
{
  const { exports: e, mem } = await load();
  const rows = 7, cols = 5, aOff = 0;
  const xOff = rows * cols * 4, yOff = xOff + cols * 4;
  for (let i = 0; i < rows * cols; i++) mem[aOff / 4 + i] = (i % 7) * 0.25;
  for (let i = 0; i < cols; i++) mem[xOff / 4 + i] = (i % 3) * 0.5;
  e.hcs_matvec_ref(rows, cols, aOff, xOff, yOff);
  for (let r = 0; r < rows; r++) {
    let want = 0;
    for (let c = 0; c < cols; c++) want += ((r * cols + c) % 7) * 0.25 * ((c % 3) * 0.5);
    check(`matvec[${r}]`, mem[yOff / 4 + r], want);
  }
}
// matsub and matscale
{
  const { exports: e, mem } = await load();
  const rows = 7, cols = 5, aOff = 0, bOff = rows * cols * 4;
  const subOff = bOff * 2, scaleOff = subOff + bOff;
  for (let i = 0; i < rows * cols; i++) { mem[aOff / 4 + i] = i * 0.5; mem[bOff / 4 + i] = 1.25; }
  e.hcs_matsub_ref(rows, cols, aOff, bOff, subOff);
  e.hcs_matscale_ref(rows, cols, aOff, scaleOff, 2.0);
  for (let i = 0; i < rows * cols; i++) {
    check(`matsub[${i}]`, mem[subOff / 4 + i], i * 0.5 - 1.25);
    check(`matscale[${i}]`, mem[scaleOff / 4 + i], i);
  }
}
// matadd
{
  const { exports: e, mem } = await load();
  const rows = 7, cols = 5, aOff = 0, bOff = rows * cols * 4, cOff = bOff * 2;
  for (let i = 0; i < rows * cols; i++) { mem[aOff / 4 + i] = i * 0.5; mem[bOff / 4 + i] = 2; }
  e.hcs_matadd_ref(rows, cols, aOff, bOff, cOff);
  for (let i = 0; i < rows * cols; i++) check(`matadd[${i}]`, mem[cOff / 4 + i], i * 0.5 + 2);
}
// transpose
{
  const { exports: e, mem } = await load();
  const rows = 7, cols = 5, bOff = rows * cols * 4;
  for (let i = 0; i < rows * cols; i++) mem[i] = i * 0.5;
  e.hcs_transpose_ref(rows, cols, 0, bOff);
  for (let r = 0; r < rows; r++) for (let c = 0; c < cols; c++)
    check(`transpose[${r},${c}]`, mem[bOff / 4 + c * rows + r], mem[r * cols + c]);
}

function instanceMemoryBuffer(exports) { return exports.memory.buffer; }
console.log('WASM_TEST_PASS kernels=21');
