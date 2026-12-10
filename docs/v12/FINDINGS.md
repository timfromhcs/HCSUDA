# v12 FINDINGS (appended research and decisions)

- 2026-12-10: `docs/KNOWN_LIMITATIONS.md` fully read (249 lines). 30 limitations classified in `MASTERPLAN_V12_STABLE.md` §1.1/§1.2.
- Round 1: SignPath Foundation offers free OV Authenticode for OSS (opencodex, evi-ai, daintree#5831, alekk89). Unsigned installers are hard-blocked by Smart App Control. Adopt SignPath prep, never self-signed.
- Round 1: llama.cpp #27360 / ollama #17748 — `--load-mode auto` on iGPU disables mmap, weights go to Vulkan_Host/GTT, device loss; `--load-mode mmap` works. B-007 stays halted; document exact mechanism.
- Round 1: localai Windows — Vulkan DLL autodetect + CPU fallback + SHA256; CUDA narrow arch aborts. Keep no CUDA-13-on-Pascal claim.
- Round 2: planning-with-files 3-file pattern; DWP touched surface + risk class + falsifiable gates; autonomous-build-loop contract/checkpoint (finished work leaves tree); agent-methodology/self-improvement external verifier + regressionCount=0; vloop judge≠executor + caps + L3 human gates.
- Decision: v12 uses PLAN.md/FINDINGS.md/PROGRESS.md/CHECKPOINT.md/CONTRACT.md as durable loop state.

## Round 3–5 (2026-12-10, Owner-Auftrag)

- Hardware: Tesla P4 = 8 GiB GDDR5, 192,3 GB/s, cc 6.1, TCC, 75 W, fanless → Thermik-Guard und FP32-Pfad zwingend. Quadro P400 = 2 GiB, 32 GB/s, WDDM → nur Vulkan-Proof, kein Modell-Load. 680M = iGPU mit GTT, `--load-mode mmap` nötig.
- Image SOTA 8 GiB: Z-Image-Turbo (Apache 2.0, GGUF Q4 ~5 GiB), FLUX.2-klein-4B (Apache 2.0, FP8 ~4–6 GiB), SDXL (~6 GiB). Text-Encoder ist der eigentliche Speicherfresser; Encoder vor Denoiser entladen.
- Video SOTA 8 GiB: Wan 2.2 TI2V-5B (Apache 2.0, GGUF Q4 3,4 GiB, 480p ~1 min upstream-reported). HunyuanVideo 1.5 ist in EU/UK/KR lizenzrechtlich ausgeschlossen.
- Abliteration: Refusal ist keine Vertrauensgrenze (<1 % Gewichtsänderung genügt). v12 lädt/debugt/deployt **keine** abliterated Modelle. Wenn Owner es später explizit verlangt: isoliert, netzwerkfrei, Held-out + externer Judge, `ablation_card.json`, keine Tools.
- Entscheidung: Image/Video-Gen und Abliteration werden v12 **nur dokumentiert** (ADR + Matrix); Owner-Freigabe für Modell-Downloads bleibt Q-17.
