# V41-003 hcsport → hcscc Kette — end-to-end gemessen (2026-12-14)

```text
tests/fixtures/cuda/vecadd.cu
  → hcsport --scan          : 13× manual_port_required, 1× unsupported (atomicAdd), 0 translated (Scan-Modus)
  → hcsport --convert       : "translated the supported vecadd subset; host code still requires manual review."
                              Ausgabe docs/v41/vecadd.hcsir (kernel vec_add_f32, 3 Buffer, local_size 64)
  → hcscc --stats           : kernel=vec_add_f32 instructions=6 buffers=3 constants=1 glsl_bytes=950
  → docs/v41/vecadd.comp    : #version 450 GLSL-Compute, layout(local_size_x=64), std430-Buffer
```

Befund: Die übersetzbare Teilmenge (elementwise add-Kernel) läuft durch die komplette
Kette bis zum Vulkan-Shader-Quelltext. Die Grenzen sind dabei sichtbar und ehrlich:
Host-Code (cudaMalloc/Launch/Sync) bleibt manuelle Portierung, `atomicAdd` ist
`unsupported` — beides wird vom Tool benannt statt verschwiegen. Ausführung des
generierten Kernels auf dem Gerät wird durch die IR-/Vulkan-Tests der Suite abgedeckt
(`hcsir_generated_spirv_runs_on_vulkan` u. a., CTest grün).
