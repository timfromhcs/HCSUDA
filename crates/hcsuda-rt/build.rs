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
    if let Some((dir, lib)) = find_shim_lib() {
        println!("cargo:rustc-link-search=native={}", dir.display());
        println!(
            "cargo:rustc-link-lib=dylib={}",
            lib.trim_end_matches(".lib").trim_start_matches("lib")
        );
        println!("cargo:rerun-if-changed=build/v12-windows-tests/RelWithDebInfo/hcsuda_shim.dll");
    } else {
        println!("cargo:warning=hcsuda_shim import library not found; FFI tests will SKIP");
    }
}
