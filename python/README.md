# HCSUDA Python Package (`hcsuda`)

Pure-Python fallback API for **HCSUDA (HCS Unified Compute Runtime)**: byte-level `Q8_0` quantization helpers and `platform_info()`.

The published wheel does not contain the native Vulkan/CPU runtime. Native calls are used only when an externally provided `hcsuda.dll` / `libhcsuda.so` is discoverable; `platform_info()["native_loaded"]` reports the actual state. The `10.0.0rc1` wheel reports `native_loaded=False`, so it provides no native device probe or native kernel dispatch.

* Repository: <https://github.com/timfromhcs/HCSUDA>
* Cloud Studio: <https://hcsuda-webgpu-demo.vercel.app>
