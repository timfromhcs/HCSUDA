//! Parity and conformance tests for hcsuda-trans.
//!
//! The accepted fixtures mirror `tests/unit/test_translate.cpp` exactly — the
//! expected HCSIR fragments, report fields and CPU-reference results come from
//! the C++ conformance suite, so a green run here means the Rust translator
//! agrees with the C++ oracle on the documented subset.

use hcsuda_ir::RunArgs;
use hcsuda_trans::{scan, scan_to_json, translate, TranslateError};

const INDEX_1D: &str = "int i = blockIdx.x * blockDim.x + threadIdx.x;";

fn fixture_vecadd_cu() -> String {
    // Same fixture the C++ test reads from tests/fixtures/cuda/vecadd.cu.
    let kernel = "__global__ void vec_add_f32(const float* a, const float* b, float* c, int n)\n";
    let body = "{\n    int i = blockIdx.x * blockDim.x + threadIdx.x;\n    if (i < n) {\n        c[i] = a[i] + b[i];\n    }\n}\n";
    let host = "\nint launch(float* a, float* b, float* c, int n)\n{\n    float *da = nullptr, *db = nullptr, *dc = nullptr;\n    cudaMalloc(&da, static_cast<size_t>(n) * sizeof(float));\n    cudaMalloc(&db, static_cast<size_t>(n) * sizeof(float));\n    cudaMalloc(&dc, static_cast<size_t>(n) * sizeof(float));\n    vec_add_f32<<<4, 256>>>(da, db, dc, n);\n    cudaDeviceSynchronize();\n    atomicAdd(&dc[0], 1.0f);\n    cudaFree(da);\n    cudaFree(db);\n    cudaFree(dc);\n    return 0;\n}\n";
    format!("{kernel}{body}{host}")
}

#[test]
fn vecadd_fixture_translates_like_cxx() {
    let source = fixture_vecadd_cu();
    let (hcsir, report) = translate(&source).expect("translate");
    assert!(hcsir.contains("kernel vec_add_f32"), "{hcsir}");
    assert!(hcsir.contains("buffer 0 a : f32"), "{hcsir}");
    assert!(hcsir.contains("sum = add va, vb"), "{hcsir}");
    assert!(report.contains("\"translated\":1"), "{report}");

    // Compile + run through the Rust IR mirror (C++ test does hcs::ir::compile/run).
    let module = hcsuda_ir::parser::compile(&hcsir).expect("compile");
    let n = 1001u32;
    let mut a: Vec<f32> = (0..n).map(|i| (i % 17) as f32 * 0.25).collect();
    let mut b: Vec<f32> = (0..n).map(|i| (i % 13) as f32 * 0.5).collect();
    let mut c: Vec<f32> = vec![0.0; n as usize];
    let mut args = RunArgs {
        buffers: vec![(0, &mut a), (1, &mut b), (2, &mut c)],
        params: vec![1.0],
    };
    hcsuda_ir::run(&module, &mut args, n).expect("run");
    for i in 0..n as usize {
        let expected = a[i] as f64 + b[i] as f64;
        assert!((c[i] as f64 - expected).abs() < 1e-5, "index {i}");
    }
}

#[test]
fn elementwise_shapes_match_cxx_oracle() {
    let shapes: [(&str, &str, &str, usize); 6] = [
        ("vecsub", "sum = sub va, vb", "", 3),
        ("vecmul", "sum = mul va, vb", "", 3),
        ("vecscale", "sum = mul alpha, va", "", 2),
        ("fma", "sum = fma alpha, vb, va", "", 3),
        ("axpby", "sum = add ta, tb", "", 3),
        ("vecdiv", "sum = div va, vb", "", 3),
    ];
    for (name, opcode, _, _) in shapes {
        let source = match name {
            "vecsub" => format!("__global__ void vec_sub(float* a, float* b, float* c, int n) {{ {INDEX_1D} if (i < n) {{ c[i] = a[i] - b[i]; }} }}"),
            "vecmul" => format!("__global__ void vec_mul(float* a, float* b, float* c, int n) {{ {INDEX_1D} if (i < n) {{ c[i] = a[i] * b[i]; }} }}"),
            "vecscale" => format!("__global__ void vec_scale(float* a, float* c, float alpha, int n) {{ {INDEX_1D} if (i < n) {{ c[i] = alpha * a[i]; }} }}"),
            "fma" => format!("__global__ void vec_fma(float* a, float* b, float* c, float alpha, int n) {{ {INDEX_1D} if (i < n) {{ c[i] = alpha * b[i] + a[i]; }} }}"),
            "axpby" => format!("__global__ void vec_axpby(float* a, float* b, float* c, float alpha, float beta, int n) {{ {INDEX_1D} if (i < n) {{ c[i] = alpha * a[i] + beta * b[i]; }} }}"),
            _ => format!("__global__ void vec_div(float* a, float* b, float* c, int n) {{ {INDEX_1D} if (i < n) {{ c[i] = a[i] / b[i]; }} }}"),
        };
        let (hcsir, report) = translate(&source).unwrap_or_else(|e| panic!("{name}: {e}"));
        assert!(hcsir.contains(opcode), "{name}: {hcsir}");
        let expect_op = format!(
            "\"operation\":\"{}\"",
            match name {
                "vecsub" => "vecsub",
                "vecmul" => "vecmul",
                "vecscale" => "vecscale",
                "fma" => "fma",
                "axpby" => "axpby",
                _ => "vecdiv",
            }
        );
        assert!(report.contains(&expect_op), "{name}: {report}");
        let _ = opcode; // already asserted
    }
}

#[test]
fn scalar_broadcast_shapes_match_cxx() {
    let shapes: [(&str, &str); 5] = [
        ("sadd", "sum = add va, alpha"),
        ("sadd_rev", "sum = add va, alpha"),
        ("ssub", "sum = sub va, alpha"),
        ("smul", "sum = mul va, alpha"),
        ("sdiv", "sum = div va, alpha"),
    ];
    for (name, opcode) in shapes {
        let source = match name {
            "sadd" => format!("__global__ void sadd(float* a, float* c, float alpha, int n) {{ {INDEX_1D} if (i < n) {{ c[i] = a[i] + alpha; }} }}"),
            "sadd_rev" => format!("__global__ void sadd_rev(float* a, float* c, float alpha, int n) {{ {INDEX_1D} if (i < n) {{ c[i] = alpha + a[i]; }} }}"),
            "ssub" => format!("__global__ void ssub(float* a, float* c, float alpha, int n) {{ {INDEX_1D} if (i < n) {{ c[i] = a[i] - alpha; }} }}"),
            "smul" => format!("__global__ void smul(float* a, float* c, float alpha, int n) {{ {INDEX_1D} if (i < n) {{ c[i] = a[i] * alpha; }} }}"),
            _ => format!("__global__ void sdiv(float* a, float* c, float alpha, int n) {{ {INDEX_1D} if (i < n) {{ c[i] = a[i] / alpha; }} }}"),
        };
        let (hcsir, report) = translate(&source).unwrap_or_else(|e| panic!("{name}: {e}"));
        assert!(hcsir.contains(opcode), "{name}: {hcsir}");
        let op = match name {
            "sadd" | "sadd_rev" => "vecadd_scalar",
            "ssub" => "vecsub_scalar",
            "smul" => "vecmul_scalar",
            _ => "vecdiv_scalar",
        };
        assert!(
            report.contains(&format!("\"operation\":\"{op}\"")),
            "{name}: {report}"
        );
    }
}

#[test]
fn row_major_2d_matches_cxx() {
    let source = "__global__ void mat_add2d(float* a, float* b, float* c, int rows, int cols) {\n    int row = blockIdx.y * blockDim.y + threadIdx.y;\n    int col = blockIdx.x * blockDim.x + threadIdx.x;\n    if (row < rows && col < cols) {\n        int i = row * cols + col;\n        c[i] = a[i] + b[i];\n    }\n}\n";
    let (hcsir, report) = translate(source).expect("translate");
    assert!(hcsir.contains("kernel mat_add2d"), "{hcsir}");
    assert!(hcsir.contains("i = invocation"), "{hcsir}");
    assert!(hcsir.contains("sum = add va, vb"), "{hcsir}");
    assert!(
        report.contains("\"index_model\":\"2d_row_major\""),
        "{report}"
    );

    // Reordered int parameters still translate (cols/rows derived from guard).
    let reordered = "__global__ void mat_add2d_reordered(float* a, float* b, float* c, int cols, int rows) {\n    int row = blockIdx.y * blockDim.y + threadIdx.y;\n    int col = blockIdx.x * blockDim.x + threadIdx.x;\n    if (row < rows && col < cols) {\n        int i = row * cols + col;\n        c[i] = a[i] + b[i];\n    }\n}\n";
    let (hcsir2, report2) = translate(reordered).expect("translate");
    assert!(hcsir2.contains("kernel mat_add2d_reordered"));
    assert!(report2.contains("\"index_model\":\"2d_row_major\""));

    // Scalar 2-D variant with reversed guard order.
    let scalar = "__global__ void mat_add2d_scalar(float* a, float* c, int cols, int rows, float alpha) {\n    int row = blockIdx.y * blockDim.y + threadIdx.y;\n    int col = blockIdx.x * blockDim.x + threadIdx.x;\n    if (col < cols && row < rows) {\n        int i = row * cols + col;\n        c[i] = a[i] + alpha;\n    }\n}\n";
    let (hcsir3, _) = translate(scalar).expect("translate");
    assert!(hcsir3.contains("sum = add va, alpha"), "{hcsir3}");
}

#[test]
fn rejects_match_cxx_messages() {
    let cases: [(String, &str); 9] = [
        (
            "__global__ void bad(float* a, float* b, float* c, float alpha, int n) {\n    int i = blockIdx.x * blockDim.x + threadIdx.x;\n    c[i] = a[i] + b[i];\n    atomicAdd(&c[0], 1.0f);\n}\n".into(),
            "atomic",
        ),
        (
            format!("__global__ void k(float* a, float* b, float* c, int n) {{ {INDEX_1D} if (i <= n) {{ c[i] = a[i] + b[i]; }} }}"),
            "unsupported kernel condition: if(i<=n)",
        ),
        (
            format!("__global__ void k(float* a, float* b, float* c, int n) {{ {INDEX_1D} if (0) {{ c[i] = a[i] + b[i]; }} }}"),
            "unsupported kernel condition: if(0)",
        ),
        (
            format!("__global__ void k(float* a, float* b, float* c, int flag, int n) {{ {INDEX_1D} if (flag) {{ c[i] = a[i] + b[i]; }} }}"),
            "unsupported kernel condition: if(flag)",
        ),
        (
            "__global__ void dup(float* a, float* a, float* c, int n) {\n    int i = blockIdx.x * blockDim.x + threadIdx.x;\n    if (i < n) { c[i] = a[i] + a[i]; }\n}\n".into(),
            "duplicate parameter name: a",
        ),
        (
            "__global__ void extra(float* a, float* b, float* c, float* d, int n) {\n    int i = blockIdx.x * blockDim.x + threadIdx.x;\n    if (i < n) {\n        c[i] = a[i] + b[i];\n        d[i] = a[i] * b[i];\n    }\n}\n".into(),
            "exactly one buffer write",
        ),
        (
            "__global__ void extra_local(float* a, float* b, float* c, int n) {\n    int i = blockIdx.x * blockDim.x + threadIdx.x;\n    float t = a[i] * b[i];\n    if (i < n) { c[i] = a[i] + b[i]; }\n}\n".into(),
            "extra statements",
        ),
        (
            format!("__global__ void k(float* a, float* b, float* c, int n) {{ {INDEX_1D} if (i < n && false) {{ c[i] = a[i] + b[i]; }} }}"),
            "unsupported kernel condition",
        ),
        (
            "__global__ void k2d_bad(float* a, float* b, float* c, int rows, int cols) { int row = blockIdx.y * blockDim.y + threadIdx.y; int col = blockIdx.x * blockDim.x + threadIdx.x; int i = col * rows + row; if (row < rows && col < cols) { c[i] = a[i] + b[i]; } }".into(),
            "row-major 2-D kernels must define i = row * cols + col",
        ),
    ];
    for (source, expect) in cases {
        let err = translate(&source).expect_err("must reject");
        match err {
            TranslateError::Unsupported(detail) => {
                assert!(
                    detail.contains(expect),
                    "got '{detail}', want substring '{expect}'"
                );
            }
            other => panic!("wrong error class: {other:?}"),
        }
    }

    // No __global__ at all.
    let err = translate("int main() { return 0; }\n").unwrap_err();
    assert!(matches!(err, TranslateError::Unsupported(_)));
}

#[test]
fn unguarded_kernel_still_translates_like_cxx() {
    let source = "__global__ void vec_add_plain(float* a, float* b, float* c, int n) {\n    int i = blockIdx.x * blockDim.x + threadIdx.x;\n    c[i] = a[i] + b[i];\n}\n";
    let (hcsir, _) = translate(source).expect("translate");
    assert!(hcsir.contains("sum = add va, vb"), "{hcsir}");
}

#[test]
fn min_max_shapes_translate_like_cxx() {
    for (name, opcode) in [
        ("vec_min", "sum = min va, vb"),
        ("vec_max", "sum = max va, vb"),
    ] {
        let source = format!("__global__ void {name}(float* a, float* b, float* c, int n) {{ {INDEX_1D} if (i < n) {{ c[i] = {}(a[i], b[i]); }} }}", if name == "vec_min" { "min" } else { "max" });
        let (hcsir, report) = translate(&source).unwrap_or_else(|e| panic!("{name}: {e}"));
        assert!(hcsir.contains(opcode), "{name}: {hcsir}");
        let op = if name == "vec_min" {
            "vecmin"
        } else {
            "vecmax"
        };
        assert!(report.contains(&format!("\"operation\":\"{op}\"")));
    }
}

#[test]
fn warp_and_library_constructs_rejected_like_cxx() {
    let unsupported = [
        "__global__ void warp_k(float* a, int n) { int i = blockIdx.x * blockDim.x + threadIdx.x; float v = __shfl_sync(0xffffffff, a[i], 0); a[i] = v; }",
        "__global__ void coop_k(float* a) { __syncthreads(); a[0] = 1.0f; }",
        "void host_cublas() { cublasHandle_t h; cublasCreate(&h); }",
        "__device__ float helper(float x) { return x + 1.0f; }\n__global__ void helper_k(float* a, float* c, float alpha, int n) { int i = blockIdx.x * blockDim.x + threadIdx.x; if (i < n) { c[i] = alpha * a[i]; } }",
        "template <typename T> T id(T x) { return x; }\n__global__ void helper_k(float* a, float* c, float alpha, int n) { int i = blockIdx.x * blockDim.x + threadIdx.x; if (i < n) { c[i] = alpha * a[i]; } }",
    ];
    for source in unsupported {
        let err = translate(source).expect_err("must reject");
        assert!(
            matches!(err, TranslateError::Unsupported(_)),
            "{source}: {err:?}"
        );
    }
}

#[test]
fn scan_matches_cxx_fixture_report() {
    // From the C++ fixture file: kernel + host code with cudaMalloc/atomicAdd etc.
    let source = fixture_vecadd_cu();
    let report = scan(&source).expect("scan");
    // C++ expectations (test_hcsport.cpp hcsport_scan_reports_constructs...):
    // kernel body: blockIdx + blockDim + threadIdx = 3;
    // host: __global__, <<<, cudaMalloc x3, cudaDeviceSynchronize, cudaFree x3 = 9.
    assert_eq!(report.manual_count, 12, "manual findings for fixture");
    assert_eq!(report.unsupported_count, 1, "atomicAdd is unsupported");
    assert!(report.findings.iter().any(|f| f.construct == "<<<"));
    assert!(report.findings.iter().any(|f| f.construct == "__global__"));
    assert!(report.findings.iter().any(|f| f.construct == "atomicAdd"));

    let json = scan_to_json(&report);
    assert!(json.contains("\"scanner\":\"hcsport/1\""));
    assert!(json.contains("\"translated\":0"));
    assert!(json.contains("\"host_unchanged\":0"));
}

#[test]
fn scan_ignores_keywords_in_comments_and_strings_like_cxx() {
    let source = "// __global__ threadIdx cudaMalloc in a comment\n/* blockIdx __syncthreads */\nconst char* s = \"<<< atomicAdd <<<\";\n";
    let report = scan(source).expect("scan");
    assert_eq!(
        report.manual_count, 0,
        "no real findings inside comments/strings"
    );
    assert_eq!(report.unsupported_count, 0);

    // After the comments, a real keyword is still found.
    let real = "/* noise */ __global__ void k(float* a) { a[0] = 1.0f; }\n";
    let report2 = scan(real).expect("scan");
    assert_eq!(report2.manual_count, 1);
    assert_eq!(report2.findings[0].construct, "__global__");
}
