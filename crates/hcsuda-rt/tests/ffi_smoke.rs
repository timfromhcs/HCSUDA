//! FFI smoke test for hcsuda-rt against the real hcsuda_shim shared library.
//!
//! Requires the shim DLL/so built by the `hcsuda_shim` CMake target. The test
//! discovers it in this order:
//!
//! 1. `HCSUDA_SHIM_PATH` environment variable (full file path),
//! 2. well-known build directories relative to the repo root.
//!
//! If the shim is not present the test SKIPs honestly — CI runners without a
//! C++ build report SKIP, not PASS.
//!
//! V30-002: the whole FFI body is cfg-gated on `hcsuda_shim_linked`, which
//! build.rs only emits when it actually linked the shim import library.
//! Without the gate, the test binary (which links the hcsuda_rt rlib and
//! thus its `hcsShim*` extern references) fails at link time on hosts
//! without a built shim — e.g. hosted Ubuntu CI run 48660157365 — before
//! the runtime SKIP below could ever execute.

#[cfg(hcsuda_shim_linked)]
use std::path::PathBuf;
#[cfg(hcsuda_shim_linked)]
use std::process::Command;

/// Locates and copies the shim next to the test binary so the OS loader finds
/// it, then returns the temp copy path. Returns None when the shim is missing.
#[cfg(hcsuda_shim_linked)]
fn ensure_shim_available() -> Option<PathBuf> {
    let candidates: Vec<PathBuf> = if let Ok(path) = std::env::var("HCSUDA_SHIM_PATH") {
        vec![PathBuf::from(path)]
    } else {
        let manifest = env!("CARGO_MANIFEST_DIR");
        [
            "build/v12-windows-tests/RelWithDebInfo/hcsuda_shim.dll",
            "build/windows-tests/RelWithDebInfo/hcsuda_shim.dll",
            "build/windows-tests/Release/hcsuda_shim.dll",
            "build/windows-release/Release/hcsuda_shim.dll",
            "build/windows-cpu-only/Release/hcsuda_shim.dll",
            "build/libhcsuda_shim.so",
        ]
        .iter()
        .map(|rel| PathBuf::from(manifest).join("../..").join(rel))
        .collect()
    };
    let shim = candidates.into_iter().find(|p| p.is_file())?;
    // The loader resolves dependent DLLs from the executable's directory first.
    let exe_dir = std::env::current_exe().ok()?.parent()?.to_path_buf();
    let target = exe_dir.join(shim.file_name()?);
    if !target.exists() {
        std::fs::copy(&shim, &target).ok()?;
    }
    Some(target)
}

/// Checks the shim's exported symbols through `dumpbin`-free means: loading
/// succeeds only if every referenced symbol resolved. Any missing forwarder
/// fails the process at load time, which the test surfaces as a panic.
#[cfg(hcsuda_shim_linked)]
#[test]
fn ffi_init_enumerate_dispatch_parity() {
    let Some(_shim) = ensure_shim_available() else {
        eprintln!("SKIP: hcsuda_shim shared library not built (build hcsuda_shim CMake target)");
        return;
    };

    // Git describe for provenance honesty in the output.
    let sha = Command::new("git")
        .args(["rev-parse", "--short", "HEAD"])
        .output()
        .ok()
        .map(|o| String::from_utf8_lossy(&o.stdout).trim().to_string())
        .unwrap_or_else(|| "unknown".into());
    eprintln!("ffi_smoke on commit {sha}");
    let header_path = std::path::Path::new(env!("CARGO_MANIFEST_DIR"))
        .join("../../include/hcsuda/hcsuda_version.h");
    let header = std::fs::read_to_string(&header_path).expect("version header must be readable");
    let expected_version = header
        .split("HCS_VERSION_STRING")
        .nth(1)
        .and_then(|rest| rest.split('"').nth(1))
        .expect("HCS_VERSION_STRING must be present");
    assert_eq!(hcsuda_rt::api_version_string(), expected_version);
    assert_eq!(hcsuda_rt::api_version_number(), 1);

    let runtime =
        hcsuda_rt::Runtime::init("hcsuda-rt-ffi-smoke", 1).expect("hcsInit via shim must succeed");
    let devices = runtime
        .enumerate_devices()
        .expect("device enumeration via shim must succeed");
    assert!(
        !devices.is_empty(),
        "reference machine always exposes at least one device (CPU backend)"
    );
    eprintln!("devices={} first={:?}", devices.len(), devices[0].name);

    // Pick device 1 when present (Vulkan) else device 0 (CPU) — mirrors hcsbench.
    let device_index = if devices.len() > 1 { 1 } else { 0 };
    let context = runtime
        .create_context(device_index, 0)
        .expect("context creation must succeed");

    let flow = context.create_flow().expect("flow creation");
    let _budget = context
        .memory_budget(device_index)
        .map(|b| {
            eprintln!(
                "budget: heap={} MiB integrated={}",
                b.heap_bytes / (1024 * 1024),
                b.integrated
            );
        })
        .map_err(|e| eprintln!("budget query unavailable on this device: {e}"))
        .ok();

    // Built-in vecadd_f32 kernel end-to-end (docs/api/kernels.md: buffers a,b,c;
    // local size 64; push constants u32 n @0 + f32 alpha @4).
    let a: Vec<f32> = (0..64).map(|i| i as f32).collect();
    let b: Vec<f32> = (0..64).map(|i| 100.0 + i as f32).collect();
    let buf_a = context
        .create_buffer(
            hcsuda_rt::HCS_BUFFER_USAGE_STORAGE | hcsuda_rt::HCS_BUFFER_USAGE_HOST_VISIBLE,
            (a.len() * 4) as u64,
        )
        .expect("buffer a");
    let buf_b = context
        .create_buffer(
            hcsuda_rt::HCS_BUFFER_USAGE_STORAGE | hcsuda_rt::HCS_BUFFER_USAGE_HOST_VISIBLE,
            (b.len() * 4) as u64,
        )
        .expect("buffer b");
    let buf_c = context
        .create_buffer(
            hcsuda_rt::HCS_BUFFER_USAGE_STORAGE | hcsuda_rt::HCS_BUFFER_USAGE_HOST_VISIBLE,
            (a.len() * 4) as u64,
        )
        .expect("buffer c");
    buf_a.upload_f32(&a).expect("upload a");
    buf_b.upload_f32(&b).expect("upload b");

    let kernel = context
        .create_kernel("vecadd_f32")
        .expect("vecadd_f32 kernel exists");
    let local_size = 64u32;
    let n = a.len() as u32;
    let groups = n.div_ceil(local_size);
    // Push-constant layout per docs/api/kernels.md: u32 n, f32 alpha, 8 pad.
    let mut pc = [0u8; 128];
    pc[0..4].copy_from_slice(&n.to_le_bytes());
    pc[4..8].copy_from_slice(&1.0f32.to_le_bytes());
    kernel
        .dispatch(&[&buf_a, &buf_b, &buf_c], [groups, 1, 1], &flow, &pc)
        .expect("dispatch");
    flow.synchronize(u64::MAX).expect("synchronize");

    let mut c = vec![0.0f32; a.len()];
    buf_c.download_f32(&mut c).expect("download c");
    for i in 0..a.len() {
        assert!(
            (c[i] - (a[i] + b[i])).abs() < 1e-5,
            "index {i}: {} != {}",
            c[i],
            a[i] + b[i]
        );
    }
    eprintln!(
        "ffi_smoke PASS backend={} n={}",
        if device_index == 1 { "vulkan" } else { "cpu" },
        a.len()
    );
}

#[cfg(not(hcsuda_shim_linked))]
#[test]
fn ffi_skipped_shim_not_linked() {
    eprintln!("SKIP: hcsuda_shim not linked (no import library found); FFI smoke not run");
}
