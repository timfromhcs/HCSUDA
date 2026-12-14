# V30 Decisions

| ID | Decision | Evidence |
|---|---|---|
| D-001 | App-private shell is labelled an app-private shell, not official Termux, unless a verified bootstrap/SDK is used | termux-packages wiki; W^X |
| D-002 | All downloads get a consent manifest with repo/file/size/licence/revision/digest | AGENTS.md rule 11 |
| D-003 | No 9B model in the app by default; the 5.38 GiB install stays consent-gated | MainActivity.java:205-290 |
| D-004 | v17.0.0 is a major platform step, not a patch | AGENTS_HCSUDA_V29.md §4 |
| D-005 | No model-quality claim for the synthetic diffusion adapter | V28 training proof |
| D-006 (ADR-007) | Option C (bounded `/system/bin/sh` with allowlist) implements G3 now; Options A (official Termux + RUN_COMMAND) and B (SDK/proot with `PROOT_LOADER`) are owner-gated | §15.2; web research wave 4 |
| D-007 (ADR-008) | Mobile build pins NDK `29.0.14206865`, CMake 3.31.6, `BUILD_SHARED_LIBS=ON`, `GGML_BACKEND_DL=ON`, `GGML_CPU_ALL_VARIANTS=ON`, `LLAMA_BUILD_COMMON=ON`, `useLegacyPackaging=true`; KleidiAI only inside ALL_VARIANTS | §15.3; llama.cpp CMake + docs |
| D-008 | The mismatched bootstrap is quarantined, not used in a build | E-02, `Get-FileHash` |
| D-009 | All build commands set `JAVA_HOME` to the Android Studio JBR (25.0.4.1) | E-04 |
| D-010 | No adb global settings change for the phantom-process killer | AGENTS.md rule 7; §15.4 |
| D-011 | Release actions require explicit owner confirmation; the agent prepares artifacts and blockers only | AGENTS.md rule 16; E-08 |
| D-012 | No fake approval sheet or worktree/plan viewer: without server-side tool authorization and real worktree data, those controls would have no tested effect | E-14; AGENTS.md rule 14 |
| D-013 | Studio agent stream uses ReadableStream/Stop/Regenerate/threads/tool cards; REST contract remains 46/46 paths | E-14 |
| D-014 (ADR-009) | No approval sheet/worktree/plan viewer while all agent tools are read-only side-effect-free local probes; tool cards provide transparency. Approval becomes mandatory before the first side-effecting tool and must be server-side | `ADR-009.md`, E-14 |
| D-015 | Skills discovery exposed via `GET /api/v1/skills`, metadata-only from `./skills/*/SKILL.md` frontmatter; OpenAPI 47/47 live routes pass | E-16 |
