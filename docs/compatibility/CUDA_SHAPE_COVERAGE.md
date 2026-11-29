# CUDA source shape coverage (exact, tested subset)

This table is the honest answer to "how much CUDA does HCSUDA support?". It lists every CUDA C++
kernel shape that `hcsport --convert` translates, the exact HCSIR lowering and the conformance
test that proves the semantics. Everything not listed is unsupported and fails closed.

| # | CUDA source statement | HCSIR lowering | Test |
|---|---|---|---|
| 1 | `c[i] = a[i] + b[i];` | `add va, vb` | TR-01 |
| 2 | `c[i] = alpha * b[i] + a[i];` | `fma alpha, vb, va` | TR-02 |
| 3 | `c[i] = a[i] - b[i];` | `sub va, vb` | TR-04 |
| 4 | `c[i] = a[i] * b[i];` | `mul va, vb` | TR-04 |
| 5 | `c[i] = a[i] / b[i];` | `div va, vb` | TR-04 |
| 6 | `c[i] = alpha * a[i];` | `mul alpha, va` | TR-04 |
| 7 | `c[i] = alpha * a[i] + beta * b[i];` | `mul` x2 + `add` | TR-04 |
| 8 | `c[i] = a[i] + alpha;` / `alpha + a[i];` | `add va, alpha` | TR-07 |
| 9 | `c[i] = a[i] - alpha;` | `sub va, alpha` | TR-07 |
| 10 | `c[i] = a[i] * alpha;` | `mul va, alpha` | TR-07 |
| 11 | `c[i] = a[i] / alpha;` | `div va, alpha` | TR-07 |
| 12 | `c[i] = min(a[i], b[i]);` | `min va, vb` | TR-08 |
| 13 | `c[i] = max(a[i], b[i]);` | `max va, vb` | TR-08 |

Index forms: canonical 1-D (`blockIdx.x * blockDim.x + threadIdx.x`) and row-major 2-D
(`blockIdx.y` for row, `blockIdx.x` for column, `row * cols + col`), flattened to the invocation
index (TR-06). The `if (i < n)` / `if (row < rows && col < cols)` guard is **not translated**;
the caller dispatches exactly `ceil(n/64)` workgroups.

Binary/text inputs: `hcsport --inspect` classifies ELF CUBIN, fatbin and textual PTX, reports
version/target and bounded embedded-payload counts, and always sets `executable:false` (BIN-01..03).
It never extracts, decodes, loads or executes a payload.

**Unsupported** (explicit, not "coming soon"): CUBIN/SASS execution on AMD, generic PTX import,
arbitrary device C++, multiple kernels per file, loops/recursion/atomics in translated kernels,
dynamic parallelism, CUDA Driver/Runtime ABI replacement, cuBLAS/cuDNN/TensorRT/NCCL compatibility.

Accurate product phrase: *HCSUDA offers a Vulkan-based, cross-vendor compute runtime with an
expanding CUDA-source migration and compatibility layer.*
