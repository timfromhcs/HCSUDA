# HCSPORT — supported translation subset (Wave 7)

`hcsport --convert` translates **exactly thirteen** documented CUDA C++ kernel shapes. Everything else
fails closed with `HCS_E_TRANSLATION_UNSUPPORTED` and no output file is written. This is a migration
aid for source the user has rights to, not a CUDA compiler and not "full CUDA translation".

## Accepted source shapes

```cpp
/* vecadd, vecsub, vecmul, vecdiv, vecmin, vecmax — three float* buffers */
__global__ void name(float* a, float* b, float* c, int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < n) { c[i] = a[i] + b[i]; }  /* or -, *, /, min, max */
}

/* scalar broadcast — two float* buffers and a float scalar */
__global__ void name(float* a, float* c, float alpha, int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < n) { c[i] = a[i] + alpha; }  /* or -, *, / */
}

/* fma — three float* buffers and a float scalar */
__global__ void name(float* a, float* b, float* c, float alpha, int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < n) { c[i] = alpha * b[i] + a[i]; }
}

/* vecscale — two float* buffers and a float scalar */
__global__ void name(float* a, float* c, float alpha, int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < n) { c[i] = alpha * a[i]; }
}
```

Rules:

* Exactly one `__global__ void` function is translated; the first one found is used.
* Add/sub/mul/fma require three `float*` buffers; vecscale requires two. One integer count
  parameter is required in every case. A `float` scalar becomes an HCSIR `param`; otherwise a
  constant `1.0` is used.
* The canonical 1-D index expression must appear verbatim after whitespace removal.
* The assignment must be exactly one of `c[i] = a[i] + b[i];`, `c[i] = a[i] - b[i];`,
  `c[i] = a[i] * b[i];`, `c[i] = a[i] / b[i];`, `c[i] = min(a[i], b[i]);`,
  `c[i] = max(a[i], b[i]);`, `c[i] = alpha * b[i] + a[i];`, `c[i] = alpha * a[i];`,
  `c[i] = alpha * a[i] + beta * b[i];` or one of the five scalar-broadcast forms below.
  Division by zero is not portably defined on Vulkan; the caller must keep the denominator
  non-zero.
* Exactly one buffer write and one assignment statement are accepted. A second write, an
  extra local statement, or trailing tokens after the assignment are rejected with
  `HCS_E_TRANSLATION_UNSUPPORTED` rather than silently dropped.
* Duplicate parameter names (including a scalar sharing a buffer's name) are rejected;
  otherwise two HCSIR buffers would bind to the same identifier.
* Scalar-broadcast forms require two `float*` buffers and one `float` scalar; reversed
  `alpha + a[i]` is accepted for addition. Division by zero is not portable.
* Row-major 2-D kernels using `blockIdx.y * blockDim.y + threadIdx.y` and
  `blockIdx.x * blockDim.x + threadIdx.x` with `i = row * cols + col` are flattened to the
   same 1-D HCSIR; the `if (row < rows && col < cols)` guard (or its `col`-first form) is
   documented but not translated, so the caller must dispatch exactly `ceil(rows*cols/64)`
   workgroups. `rows`/`cols` are identified from the index expression and guard, so their
   order in the kernel signature is not significant.
* The machine-readable report includes `"operation"` with one of `vecadd`, `vecsub`, `vecmul`,
  `vecdiv`, `vecmin`, `vecmax`, `vecscale`, `fma`, `axpby`, `vecadd_scalar`, `vecsub_scalar`,
  `vecmul_scalar`, `vecdiv_scalar`, plus `index_model` (`1d_flat` or `2d_row_major`).
* Any condition that is not a bounds guard (`i < n`, `row < rows`, `col < cols`) is
  rejected with `HCS_E_TRANSLATION_UNSUPPORTED`, so a guard like `if (i <= n)` or
  `if (0)` can never be dropped into a kernel that computes something the source does not.
* `if (i < n)` is documented but **not translated**: the caller must dispatch exactly
  `ceil(n/64)` workgroups so buffer bounds checks provide the effect.
* Atomics, `cuda*` API calls, `__shared__`, `__syncthreads`, loops, `malloc`/`new`, cuBLAS and
  cuDNN are rejected.

## CLI arguments and errors

All tool CLIs use the shared bounded parser in `src/cli/args.h`. `hcsport` accepts
`--scan <file.cu>`, `--convert <file.cu>`, `--inspect <file>`, `--output <path>`,
`--report <path>`, `--json` and `--help`. A missing value after a value-taking flag,
an unknown flag, or combining `--scan`/`--convert`/`--inspect` returns exit code 2 with a
specific message (`missing value for <flag>`, `unknown argument: <flag>`,
`conflicting mode options`). `--help` short-circuits with the usage text. The same
missing-value/unknown-flag rules apply to `hcscc` (`--input`, `--output`, `--stats`),
`hcsdoctor` (`--json`) and `hcsgguf` (`<model.gguf>` or `--dir <directory>`); `hcsgguf`
also rejects extra positional arguments.

## Output

* `--output file.hcsir` receives an HCSIR v1 module. It can be verified with the unit tests,
  executed by the CPU interpreter, or compiled by `hcscc` and loaded on Vulkan.
* `--report file.json` receives a classification summary: `translated: 1`, the `operation` name,
  plus the counts of manual and unsupported host constructs found by the compatibility scanner.
* A warning on stderr states that manual review is still required.

## Evidence

`tests/unit/test_translate.cpp`: the checked-in MIT fixture is translated, the emitted HCSIR is
compiled and executed against a CPU reference over 1001 elements; all five additional shapes
(vecsub/vecmul/vecscale/fma/axpby) are translated, compiled and checked over 257 elements; the FMA
variant emits `fma`;
an `atomicAdd` kernel fails closed with `HCS_E_TRANSLATION_UNSUPPORTED`. CLI check:

```
hcsport --convert tests/fixtures/cuda/vecadd.cu --output out.hcsir --report report.json
```

## Binary inspection (no execution)

`hcsport --inspect <file.cubin|file.fatbin|file.ptx>` performs bounded, read-only inspection of a
user-provided binary or PTX text. It emits JSON with `kind` (`elf_cubin`, `fatbin`, `ptx_text`,
`unknown`), PTX version/target when present, `executable: false` and a reason. For ELF CUBIN it reports `elf_class`, `elf_machine` and a first `sm_XX` target token when readable.
For fatbin containers
it additionally reports bounded counts (`embedded_elf`, `embedded_ptx`, capped at 32) and the first
readable PTX version/target. Inputs above 64 MiB are rejected with `HCS_E_SECURITY_POLICY`;
malformed/unknown input fails closed.

This is **not** a CUBIN/SASS executor or decompiler. Embedded payloads are counted, never extracted,
decoded, loaded or executed. CUBIN is NVIDIA machine code and cannot run on AMD hardware; the
inspector only reports why migration is unsupported. No NVIDIA binaries or headers are bundled.

## Not implemented

* Multiple kernels per file, arbitrary CUDA C++, PTX import, CUBIN/SASS execution, CUDA library APIs.
* Inference of grid geometry from `if (i < n)`; calling code must be ported manually.
* Differential diff output against the original source (planned with the conformance corpus).
