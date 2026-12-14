//! build.rs — locate the hcsuda_shim import library for linking.
//!
//! Strategy: search well-known CMake build directories for `hcsuda_shim.lib`
//! (MSVC) or `libhcsuda_shim.so`/`libhcsuda_shim.dylib`. Emit a cargo:rustc-link-search
//! only when found, so the crate builds (docs, clippy) without the C++ tree;
//! tests that actually call FFI SKIP honestly in that case.

use std::path::PathBuf;

fn find_shim_lib() -> Option<(PathBuf, String)> {
    let manifest = PathBuf::from(env!("CARGO_MANIFEST_DIR"));
    let repo = manifest.join("../..");
    let windows_dirs = [
        "build/v12-windows-tests/RelWithDebInfo",
        "build/windows-tests/RelWithDebInfo",
        "build/windows-tests/Release",
        "build/windows-release/Release",
        "build/windows-cpu-only/Release",
    ];
    for dir in windows_dirs {
        let lib = repo.join(dir).join("hcsuda_shim.lib");
        let dll = repo.join(dir).join("hcsuda_shim.dll");
        if lib.is_file() && dll.is_file() {
            let full = lib.canonicalize().ok()?;
            return Some((full.parent()?.to_path_buf(), "hcsuda_shim.lib".to_string()));
        }
    }
    for name in ["libhcsuda_shim.so", "libhcsuda_shim.dylib"] {
        let lib = repo.join("build").join(name);
        if lib.is_file() {
            let full = lib.canonicalize().ok()?;
            return Some((
                full.parent()?.to_path_buf(),
                name.rsplit('/').next().unwrap().to_string(),
            ));
        }
    }
    None
}

fn main() {
    println!("cargo::rustc-check-cfg=cfg(hcsuda_shim_linked)");
    println!("cargo:rerun-if-env-changed=HCSUDA_NO_SHIM_LINK");
    // HCSUDA_NO_SHIM_LINK=1 forces the no-shim/hosted-CI condition locally
    // so the link-gate fix (V30-002) is reproducible on a dev machine that
    // happens to have a built hcsuda_shim in its build tree.
    let forced_off = std::env::var_os("HCSUDA_NO_SHIM_LINK").is_some();
    if !forced_off {
        if let Some((dir, lib)) = find_shim_lib() {
            println!("cargo:rustc-link-search=native={}", dir.display());
            println!(
                "cargo:rustc-link-lib=dylib={}",
                lib.trim_end_matches(".lib").trim_start_matches("lib")
            );
            // Signal to test crates (ffi_smoke) that FFI symbols are linkable.
            // Without this cfg the test binary fails at LINK time on hosts
            // without a built shim (e.g. hosted Ubuntu CI, run 48660157365):
            // the runtime SKIP in ffi_smoke can never be reached because the
            // linker aborts first on undefined hcsShim* symbols.
            println!("cargo::rustc-cfg=hcsuda_shim_linked");
            println!(
                "cargo:rerun-if-changed=build/v12-windows-tests/RelWithDebInfo/hcsuda_shim.dll"
            );
            // Windows runtime fix (found 2026-12-14): a linked test exe needs
            // hcsuda_shim.dll at process start; the in-test copy in
            // ffi_smoke::ensure_shim_available runs too late. Delay-load the
            // shim (MSVC only) so the exe starts without it on PATH and the
            // test can stage the DLL next to itself before the first call.
            // Also stage sibling hcsuda*.dll files into OUT_DIR as a fallback.
            let target = std::env::var("TARGET").unwrap_or_default();
            if target.contains("windows-msvc") {
                println!("cargo:rustc-link-arg=/DELAYLOAD:hcsuda_shim.dll");
                println!("cargo:rustc-link-lib=delayimp");
            }
            if let Ok(out_dir) = std::env::var("OUT_DIR") {
                if let Ok(entries) = std::fs::read_dir(&dir) {
                    for entry in entries.flatten() {
                        let name = entry.file_name().to_string_lossy().to_string();
                        if name.starts_with("hcsuda") && name.ends_with(".dll") {
                            let dst = PathBuf::from(&out_dir).join(&name);
                            let _ = std::fs::copy(entry.path(), dst);
                        }
                    }
                }
            }
        } else {
            println!("cargo:warning=hcsuda_shim import library not found; FFI tests will SKIP");
        }
    } else {
        println!("cargo:warning=HCSUDA_NO_SHIM_LINK set; FFI tests will SKIP");
    }
}
