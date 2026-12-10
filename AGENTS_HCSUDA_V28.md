# HCSUDA — AGENTS V28: Platform Completion, Native UX, Verified Compute, CUDA Migration and Local-First Release

> **Project:** HCSUDA — HCS Unified Compute Runtime  
> **Attribution:** Made with love by HCSMedia & timfromhcs.  
> **Plan date:** 2026-12-10  
> **Plan type:** Proposed execution contract / successor work package to the currently documented V27 and DLM plans.  
> **Execution target:** Windows 11 x64 first; every physically detected GPU and CPU backend; disposable VMs and emulators for matrix coverage; Linux/Android/Web only where an existing target is present and can be verified.  
> **Execution order:** repository and machine discovery → research → written implementation plan → local implementation → local proof → package and documentation → optional cloud work last.  
> **Status vocabulary:** `PASS`, `PARTIAL`, `BLOCKED`, `SKIP`, `NOT_RUN`. `SKIP` is never `PASS`.

---

## 0. Mission and definition of success

Turn HCSUDA into a coherent, well-designed, locally useful and verifiably correct compute platform. Improve every shipped user-facing program, make the Studio and agent workflow understandable, build a robust CPU/Vulkan compute library, expand CUDA source/PTX/API migration against the CUDA capabilities actually present on the local Pascal hardware, and deliver honest reproducible LLM, diffusion, training and kernel benchmarks.

The project must be useful even when a particular GPU feature, CUDA API, shader, model or application cannot be translated. Unsupported behavior must fail explicitly with a useful diagnostic. A green dashboard must mean that real work ran and the expected output was checked—not that a placeholder returned success.

### 0.1 Product outcomes

1. **One coherent product family:** HCSUDA Studio, CLI, local API, MCP, Windows installer, Android companion and WebGPU demo have consistent names, navigation concepts, visual identity, accessibility and truthful feature status while respecting each platform's conventions.
2. **Visible agent execution:** the user can see the agent's current repository, branch, worktree, plan, package, step, status, tool activity, validation results, blockers, approvals and last heartbeat. No fabricated live status.
3. **Reliable compute core:** CPU and Vulkan backends implement a documented set of operators with differential tests, memory/synchronization validation, performance measurements and per-device capability reporting.
4. **Practical CUDA migration:** a staged, testable migration path for source code, PTX and selected CUDA driver/runtime APIs. Support is claimed per symbol, feature, toolkit range, architecture and test—not as blanket compatibility.
5. **Application-level compatibility prototype:** an opt-in, per-application `nvcuda.dll` proxy prototype may be developed only after the translation and Driver API layers have real tested dispatch. It must not replace the machine's NVIDIA driver DLL globally.
6. **Useful AI workflows:** baseline and compare local LLM inference, diffusion image generation, small-model/adapter training and model-serving workflows across CPU and Vulkan. Large-model tests must be memory-budgeted and explicitly approved.
7. **Proof-driven release:** all important claims in README, UI, release notes, screenshots and benchmarks link to current evidence from the final commit.
8. **Cloud last:** cloud deployment is optional and begins only after local build, functional QA, benchmark, packaging, security and documentation gates pass. No model weights, user prompts, private logs, secrets or local machine inventory are uploaded by default.

### 0.2 Non-goals / claims that must not be made

- Do not claim that HCSUDA is a kernel-mode GPU driver, a universal CUDA emulator, a drop-in replacement for every CUDA application, or a full CUBIN/SASS emulator.
- Do not claim that a successful PTX parser or `sm_61` allowlist means every Pascal instruction or CUDA library is supported.
- Do not claim that Vulkan support on one AMD/NVIDIA device proves support on every Vulkan device.
- Do not claim that a tiny kernel parity test proves an LLM, diffusion or training workload works.
- Do not claim that an adapter calling `llama.cpp`, `stable-diffusion.cpp`, ONNX Runtime or another project is an entirely HCSUDA-native inference engine.
- Do not claim that a training fixture, synthetic loss decrease, initialization wrapper or checkpoint round-trip is a trained production model.
- Do not classify browser screenshots as Android screenshots, emulator tests as physical-device tests, CI software Vulkan as physical-GPU tests, or skipped tests as passed.
- Do not loosen a test or benchmark acceptance threshold just to make a run green.

---

## 1. Repository discovery and current-state reconciliation — mandatory first package

**No code edits before this package is complete.** The current public repository contains multiple plan generations and contradictory status records. Resolve them before choosing a branch, updating versions or changing existing work.

### 1.1 Read these sources in order

1. Root `AGENTS.md` and any nested `AGENTS.md`, `CLAUDE.md`, `.github/copilot-instructions.md`, Cursor rules or equivalent.
2. `git status --short --branch`, `git branch -vv`, `git worktree list`, `git remote -v`, `git log --graph --decorate --oneline -40`, `git rev-parse HEAD`, `git rev-parse origin/main` and `git diff --stat`.
3. Existing active plans: `MODEL_TO_DIFFUSION.md`, `docs/v27/MASTERPLAN_SELF_HEALING_LOOP_V27.md`, `docs/MASTERPLAN_SELF_HEALING_LOOP.md`, `docs/dlm/STATUS.md`, `docs/dlm/GATES.md`, `docs/dlm/FAILURES.md`, `docs/dlm/EVIDENCE_INDEX.md`.
4. Current ledgers: `docs/STATUS_CURRENT.md`, `docs/PROOFS.md`, `docs/KNOWN_LIMITATIONS.md`, `docs/v27/GATES.md`, `docs/v27/FAILURES.md`, `docs/v27/VISUAL_QA.md`, `docs/TEST_MATRIX.md`, `docs/compatibility/cuda-api-matrix.md`, release history and current README.
5. All open and recently merged PRs, branch list, tags, releases, GitHub Actions status and commit metadata. Use GitHub API/`gh` where authenticated and available. Record when API access is unavailable; never infer that no PRs or branches exist from an inaccessible page.
6. Existing local agent session/status files only where the current agent runtime exposes them. Do not inspect unrelated user directories or credentials.

### 1.2 Known reconciliation issues discovered from public repository files

Treat these as **items to verify**, not as live truth:

- Root `AGENTS.md` names `build/mingw-portability` at `567b06b` as the active branch and says it matches `origin/main` at the recorded snapshot.
- The root operating contract points at V27 and `MODEL_TO_DIFFUSION.md` as active planning sources.
- `docs/dlm/STATUS.md` still contains a checkpoint for `feat/v24-model-factory-dlm-diffusion` at `b64deb0` and an older active work item. It may be a historical/stale checkpoint.
- V27 `GATES.md`, the README and `docs/STATUS_CURRENT.md` have had inconsistent release/tag/commit statements in the visible public snapshots. Reconcile against actual remote refs, assets and SHA values.
- V27 explicitly records B-007 (a 9B Vulkan offload OOM halt), B-006 (a WSL path test failure), R-03 (unimplemented `cudaLaunchKernel`) and A1/A2/A3 owner gates (signing, clean VM, physical-device QA). Recheck whether each is still open, resolved or superseded before changing its state.

### 1.3 Live agent visibility

A public Git branch or committed plan is not a live agent-process monitor. Record these separately:

- `repository_branch_state`: current local branch and remote tracking branch;
- `active_plan`: file path, plan revision and active work-package ID;
- `agent_session_state`: `LIVE`, `IDLE`, `UNKNOWN` or `NOT_EXPOSED`;
- `last_heartbeat_utc`: timestamp from the actual agent runtime, if available;
- `current_step`: only from a real runtime event or persisted checkpoint.

If session telemetry is unavailable, show **“No live session signal available; last committed plan/checkpoint is …”**. Never invent an active agent, current task or running tool call.

### 1.4 Git safety and branch policy

- Never reset, clean, force-push, discard, overwrite or silently rebase user changes.
- First preserve the current working tree and identify all dirty/untracked files. Do not add them to a commit unless they belong to the approved package.
- Do not create a competing branch/worktree that edits the same files while a live agent is working.
- If a real active agent is found, inspect its plan and branch, then either continue that branch sequentially or create a follow-up branch only after the active owner/agent has checkpointed and yielded.
- If there is no live agent, create a new branch from the latest verified default branch, e.g. `feat/v28-platform-completion`, after recording the exact base SHA.
- Keep `main` protected. Use reviewable commits and a PR. Do not merge without the required owner review.
- Never use force-push. Never retag or replace an existing release asset.

**Package R0 acceptance:** exact branch/ref/commit state is recorded; active plan is selected; contradictions are resolved or retained as explicit blockers; no user diff is lost; a branch ownership decision is recorded.

---

## 2. Hardware and software inventory — run on the actual local machine

The agent must inspect the machine on which it is executing. Do not assume that repository documentation's Ryzen/Radeon, Quadro P400, Tesla P4 or any other previously used test device is the current machine. Specifically enumerate the Tesla P40 and every other GPU detected, if present.

### 2.1 Inventory goals

Collect a privacy-minimized, reproducible profile:

- OS edition/build, architecture, installed SDKs and compilers;
- CPU model, cores/threads, instruction sets, NUMA topology and current power plan;
- physical RAM, page file configuration (read-only), commit limit and current available memory;
- disks, free space and filesystem type (do not scan personal files or model contents);
- every GPU: vendor, device ID, driver version, memory size, memory type if available, PCIe link, Vulkan API/device/driver version, compute capability for NVIDIA, supported queue families, extensions, subgroup width, memory heaps and current budget;
- CUDA Driver API and Runtime versions when installed; CUDA toolkit, NVCC, NVRTC, cuobjdump, nvdisasm, Nsight tools and headers if present;
- Vulkan SDK, loader, ICDs, validation layers, `vulkaninfo`, `glslc`/`glslangValidator`, SPIR-V Tools and available profilers;
- installed Python, Rust, CMake, Ninja, MSVC/MinGW, Node, Android SDK/ADB and emulator versions;
- local model directory paths and aggregate sizes only. Do not index prompts, personal documents or model contents.

### 2.2 Suggested read-only probes

Use tools only if installed; record missing tools rather than changing the driver:

```powershell
Get-ComputerInfo | Select-Object WindowsProductName, WindowsVersion, OsBuildNumber, OsArchitecture
Get-CimInstance Win32_Processor | Select-Object Name, NumberOfCores, NumberOfLogicalProcessors
Get-CimInstance Win32_PhysicalMemory | Measure-Object Capacity -Sum
Get-CimInstance Win32_VideoController | Select-Object Name, DriverVersion, PNPDeviceID, AdapterRAM
Get-Volume | Select-Object DriveLetter, FileSystem, Size, SizeRemaining
Get-Command nvidia-smi,nvcc,vulkaninfo,cmake,ninja,cl,g++,cargo,python,node,adb -ErrorAction SilentlyContinue
nvidia-smi -L
nvidia-smi --query-gpu=name,uuid,pci.bus_id,driver_version,memory.total,memory.free,compute_cap --format=csv
nvidia-smi -q
vulkaninfo --summary
```

Some `nvidia-smi` query fields vary by driver version; if a field is rejected, record the exact error and use `nvidia-smi -q` plus CUDA samples or another documented API. Do not substitute guessed values.

### 2.3 Hardware safety rules

- All probes are read-only by default.
- Never flash firmware, change BIOS, alter the system driver, install a replacement display driver, change registry DLL search settings, replace files in System32, modify page-file settings or change global environment variables without explicit separate approval.
- Do not start a benchmark while another high-memory workload is running.
- Before each GPU or model run, calculate host RAM, GPU VRAM, shared/UMA budget, model mapping, KV cache, workspace, scratch memory and output memory. Enforce a configurable hard cap with headroom.
- A test that would exceed the budget is `BLOCKED_MEMORY_BUDGET`, not a challenge to try anyway.
- Stop on driver reset, device loss, thermal/power fault, OOM, repeated timeouts or unexpected host instability. Save logs and do not retry an identical unsafe experiment.

**Package R1 acceptance:** a redacted `docs/v28/hardware/HARDWARE_PROFILE.json`, a human-readable report and a toolchain inventory exist; machine identifiers and usernames are removed; the P40 and every additional GPU are either positively identified or recorded as absent/unavailable.

---

## 3. Research-first workflow and source quality

Before implementing each major package, search current primary documentation and upstream code. Save the research date, version/commit, license, URL, why relevant, conclusions, and what was rejected. Prefer official specifications, upstream source and reproducible benchmark methods over marketing copy or unsourced blog posts.

### 3.1 Research subjects

- Vulkan compute, SPIR-V, shader compilers, subgroup operations, descriptor indexing, memory model, synchronization, validation layers and performance instrumentation.
- CUDA Driver API, CUDA Runtime API, PTX ISA, target-specific SASS/CUBIN/fatbin behavior, toolkit/driver compatibility and Pascal architecture constraints.
- Source migration projects such as HIPIFY; runtime/binary compatibility research such as ZLUDA; CUDA Rust bindings and PTX parsers. Treat them as reference implementations, not automatically safe dependencies.
- LLM inference backends and benchmark methodology; diffusion implementations; CPU/Vulkan model kernels; LoRA and training frameworks.
- Coding-agent harness practices: plan-first, durable checkpoints, narrow tools, review separation, measurable budgets, stop conditions, skills and MCP least privilege.
- Product design systems and platform guidance: Windows Fluent/WinUI conventions, web responsive patterns and WCAG, Android Material 3 adaptive layouts.
- UI verification: Playwright visual snapshots, accessibility tree/axe tests, keyboard flows, native desktop UI automation, Android emulator/device capture and VM clean-install testing.

### 3.2 Source and dependency admission

For each new dependency:

1. Identify upstream canonical repository and exact tag/commit.
2. Review license, transitive licenses, notices, known security issues and binary provenance.
3. Determine whether it is build-only, test-only, optional runtime or mandatory runtime.
4. Pin exact version and record hash where practical.
5. Add it to the SBOM and third-party notice.
6. Ensure local/offline core works after the dependency is installed; no hidden network call at runtime.
7. Run a small isolated proof before integrating.

Do not add a large framework simply because it is fashionable. Reuse an existing project boundary where it is reliable and lawful.

---

## 4. Agent operating model — bounded self-healing, never self-approving

### 4.1 Controller and work packets

Use one engineering controller to sequence work. Independent subagents may conduct read-only research, inspect separate modules or perform independent review, but only one writer owns a given file/module at a time.

Every work packet must include:

- ID, objective and user-facing value;
- current evidence and exact base commit;
- in-scope and out-of-scope files;
- implementation hypothesis;
- acceptance tests and independent verifier;
- memory/time/tool-call budget;
- expected artifacts and checkpoint path;
- rollback strategy;
- required approval level.

### 4.2 Self-healing loop

For each failure:

1. Observe: branch, worktree, command, full log, exit code, device, memory and current gate.
2. Classify: regression, environment/toolchain, hardware/resource, upstream/dependency, unsupported feature, flaky test or documentation drift.
3. Write one falsifiable root-cause hypothesis.
4. Make the smallest reversible change.
5. Run the focused failing test.
6. Run relevant regression tests.
7. Run the full required gate set for that package.
8. Ask an independent reviewer/verifier to inspect the diff and evidence.
9. Record the outcome and update the status ledger.
10. Repeat only when the next attempt is materially different and evidence-backed.

Maximum: **three distinct evidence-backed repair attempts per failure ID**. After that, stop and create a precise blocker with logs, minimum reproducer, known facts, failed hypotheses and required external input. No endless loops.

### 4.3 Two-plane verification

Separate the implementation proposer from the verifier:

- The implementation agent may change code and add tests, but may not weaken existing evaluator thresholds, delete failing tests, rewrite golden outputs to fit the implementation, or change holdout test data.
- The verifier uses the documented acceptance contract and independent test data. It reviews the diff, exact test commands, failures and raw output.
- A gate owner (human or protected CI policy) decides release readiness. The agent cannot self-declare a stable release.
- Changes to tests, benchmarks, expected output or thresholds require a reasoned change record and independent review.

### 4.4 Durable state and context management

Keep state outside the model prompt:

```text
docs/v28/
  MASTERPLAN.md
  STATUS.md
  WORK_ITEMS.md
  GATES.md
  FAILURES.md
  DECISIONS.md
  EVIDENCE_INDEX.md
  HARDWARE_PROFILE.json
  research/...
  ui/...
  runtime/...
  cuda/...
  benchmarks/...
  release/...
```

Every checkpoint must include `timestamp_utc`, branch, commit, work item, files changed, commands, exit codes, test counts, skipped count, environment, GPU, memory budget, artifact hashes, known failures, next action and approval/blocker state. Do not write vague summaries such as “all tests green”.

### 4.5 Tool and MCP policy

Use narrow, typed tools with the smallest necessary permissions.

| Tool category | Default permission | Rules |
|---|---|---|
| Repository read/search | Allow | Workspace only; no secrets or unrelated user folders |
| Local build/test | Allow | Process and memory budgets; logs retained |
| Local file edits | Allow in assigned worktree | Never touch user files outside the repo |
| Web research | Read-only | Prefer upstream/official sources; cite and record revision/date |
| Browser/Playwright | Allow local test targets | No external account session or production mutations by default |
| Vulkan/CUDA hardware probes | Read-only | No driver/firmware changes |
| Model/dataset download | Approval-gated | Show repo, revision, filename, size, license, digest and storage requirement first |
| Package installation | Scoped approval | Prefer pinned project-local tools; do not silently install drivers or global services |
| Git commit | Allowed on assigned branch | Only scoped files; verified diff and tests first |
| Git push / PR creation | Approval-gated unless explicitly delegated | Never force push; no merge without review |
| Cloud/deployment | Last-stage approval | Local gates must pass; no private data/model upload |
| Destructive/system admin | Deny | Requires separate explicit owner authorization and a documented rollback |

MCP servers must use explicit tool allowlists, typed schemas, request timeouts, bounded output, permission checks outside the model, redacted logs and an audit trail. Keep credentials in the host secret store or environment injection; never add tokens to `.mcp.json`, shell history, screenshots, logs or Git. A skill describes a workflow; an MCP server exposes controlled data/actions. Do not confuse the two.

Recommended project-specific integrations, only when available and justified:

- Git: status, diff, log, branch and PR metadata;
- GitHub: issues, PR and CI read; writes only on approval;
- Filesystem: repository root only;
- Playwright/browser: local Studio test server only;
- Android/ADB: emulator/device test target only;
- Build/test runner: named commands and bounded timeouts;
- Hardware diagnostics: read-only local commands.

Never expose a generic `run_any_shell`, unrestricted filesystem, arbitrary network fetch, global system setting or unrestricted deployment tool to the agent.

---

## 5. Product UX and UI redesign — all programs, platform-native

The current project already has a browser-based Studio, CLI tools and an Android companion. Do not make every screen identical. Share tokens, terminology and interaction principles, but adapt layout, controls and navigation to each platform.

### 5.1 Design audit before redesign

Inventory every screen, route, CLI command, settings panel, dialog, installer screen and Android activity. For each, record:

- user persona and job-to-be-done;
- entry point and expected next action;
- primary action and secondary actions;
- current states: loading, empty, success, partial, error, offline, busy and permission denied;
- destructive or expensive actions and confirmation/preview;
- accessibility semantics and keyboard path;
- platform, viewport, DPI and input method;
- performance/startup footprint;
- test coverage and screenshot baseline.

Use a severity-ranked issue list: blocker, major, moderate, polish. Fix broken workflows before decorative redesign.

### 5.2 Information architecture

Make the product's top-level navigation consistent around these concepts:

1. **Overview:** machine health, detected devices, backend status, memory budget and recent jobs.
2. **Compute:** devices, capabilities, kernels, shaders, memory, flows and benchmarks.
3. **AI Models:** local model library, metadata/license, runtime compatibility, memory fit and install/manage actions.
4. **Inference:** chat/text generation, vision where supported, image/diffusion jobs and batch queues.
5. **Training:** datasets, adapters, training configuration, budget preview, progress, checkpoints and evaluation.
6. **CUDA Porting:** source/PTX inspection, compatibility report, translation preview, build/run results and unsupported APIs.
7. **Agent:** active plan, branch, work items, event stream, diffs, approvals, tests and checkpoints.
8. **Diagnostics:** logs, crash reports, validation warnings, environment report and exportable support bundle.
9. **Settings:** backend policy, resource limits, model paths, theme, language, accessibility and privacy.

Only show pages that actually have usable implementations. An incomplete feature must have an explicit experimental label and must not present fake controls.

### 5.3 Core Studio layout

Use a clear application shell:

- left navigation rail/sidebar on desktop; compact navigation/drawer on narrower screens;
- top bar with app identity, selected device/backend, resource guard and status;
- main work area with a maximum readable content width, strong hierarchy and consistent spacing;
- right contextual inspector only when it adds value;
- bottom/side activity panel for jobs, logs and errors, not an always-open wall of text;
- persistent job/agent state across routes;
- clear offline/local indicator and explicit cloud indicator when relevant.

Avoid dense cards containing every metric at once. Group related information, show a small useful summary, and allow drill-down for raw details.

### 5.4 UI quality requirements

- Use a token-driven design system: color roles, typography scale, spacing, radii, elevation, focus, motion, icon sizes, semantic states and component states.
- Provide light and dark themes with sufficient contrast; never encode status by color alone.
- Use typography and spacing to distinguish page title, section title, body, labels and metadata.
- Prefer clear labels and meaningful icons; tooltips supplement but do not replace labels for primary actions.
- Buttons must state the action; destructive actions need preview/confirmation and an undo/recovery path where practical.
- Show real progress (phase + completed/total + elapsed + cancellation) rather than an indeterminate spinner when progress is measurable.
- Every interactive control must work, have disabled/loading/error states and be covered by an interaction test.
- Forms require inline validation and clear error recovery.
- Support keyboard-only navigation, visible focus, screen readers, scalable text, high contrast and reduced motion.
- Respect user locale, time zone, decimal separators, units and language; no mixed-language labels or placeholder text in released UI.
- Avoid fake percentages, placeholder benchmarks, decorative empty charts and synthetic “GPU active” indicators.

### 5.5 Platform-specific direction

**Windows 11 desktop / installer**

- Use native Windows conventions for windowing, title bars, menus, keyboard shortcuts, notifications, file pickers and accessibility.
- Respect 100–200%+ DPI scaling, resizing, snapping, multiple monitors, dark/light theme, Windows high-contrast settings and reduced motion.
- A desktop app may host Studio in WebView2 or a browser surface, but provide a proper app shell: lifecycle, tray behavior only if useful, update/repair/uninstall, logging, first-run flow and deep links.
- Installer must show components, disk footprint, destination, selected backend and driver prerequisites before installation. No driver replacement.
- Validate clean install, upgrade, repair, uninstall and rollback in disposable Windows VMs.

**Web Studio**

- Responsive from small mobile width to ultrawide desktop; reflow information rather than simply shrinking the desktop layout.
- Use semantic HTML, landmarks, native controls where possible, ARIA only when needed, and stable accessible names.
- Ensure browser refresh, back/forward, session recovery and offline/local server states behave correctly.
- Do not expose a remote control surface by default; bind to loopback unless explicitly configured and secured.

**Android / SHWTY Mobile**

- Use Material 3 and adaptive window size classes: compact, medium, expanded, large and extra-large when applicable.
- Reflow/reveal/change presentation as width changes; support portrait, landscape, foldable/resizable windows and tablets.
- Respect Android system bars, edge-to-edge insets, navigation/back gestures, touch target size, permissions, battery/network restrictions and lifecycle/process death.
- Phone is a companion controller, not a squeezed desktop clone. Prioritize job status, quick controls, approval, logs/alerts and device discovery.
- Test real APK on an emulator and at least one physical Android device before making physical-device claims.

### 5.6 Required high-value screens

**Dashboard:** detected GPUs and CPU, real backend state, temperature/power where available, memory usage/budget, active jobs, recent benchmark, warnings and one-click diagnostics.

**Device detail:** vendor/model/driver/API versions, compute capability (only when real), Vulkan extensions/limits, memory heaps/budget, subgroup information, supported operator families, validation status and benchmark history.

**Model catalog:** model source, license, exact revision, file size, quantization, tokenizer, architecture, modality, context, backend compatibility, memory estimate, available disk, verified checksum, local/remote state and safe install/remove actions. Do not display a model as ready until it is actually validated.

**Inference workspace:** model selection, prompt, context/batch settings, stream output, stop/cancel, token counters, TTFT/decode rate, memory, backend, seed and reproducible run metadata. Never expose secrets in prompt history or logs.

**Training workspace:** dataset/license, split and hash, training method, base model, trainable parameter count, learning rate, step count, validation, estimated VRAM/RAM/disk, budget gate, checkpoints, resume and evaluation. Require a budget preview before run.

**CUDA Porting workspace:** source/PTX file selection, no silent execution, compatibility matrix, source-to-HCSIR diff, unsupported statements, target devices, compiler output, generated artifacts, test results and a clear “not binary-compatible” warning where applicable.

**Agent activity view:** see Section 6. This is a key product requirement, not just a log viewer.

### 5.7 Brand and iconography

Create original, editable SVG assets; do not imitate NVIDIA, AMD, Intel, Vulkan, CUDA or other trademark logos.

Deliver:

- primary horizontal HCSUDA wordmark;
- compact square app mark;
- monochrome and reversed versions;
- light/dark variants;
- Windows `.ico`, Android adaptive icon foreground/background and web favicon;
- installer header and GitHub social-preview design;
- component icon set with consistent stroke/shape and optical alignment.

The symbol should communicate unified compute / connected execution / a compute core without copying a vendor's eye, arrow, chip or three-letter monogram. It must remain recognisable at 16 px and 32 px. Keep “Made with love by HCSMedia & timfromhcs” as attribution, not as the primary product title. Render each SVG at target sizes and inspect the rasterized results.

**Package R2–R6 acceptance:** screen inventory complete, design decisions recorded, all primary journeys implemented, screenshots updated, no dead controls, accessibility and platform tests passing or explicitly blocked.

---

## 6. Working agent and plan viewer — make execution transparent

The Studio must show the real active agent and its plan when the runtime exposes that information. The branch and Markdown plan alone are not proof that an agent is currently running.

### 6.1 Agent status card

Show these fields when available:

- provider/runtime and model label;
- session ID (redacted/shortened if necessary);
- current repository, branch and worktree;
- base SHA, HEAD SHA and dirty-state indicator;
- active plan path and revision;
- active work-item ID and title;
- current phase/step and last durable checkpoint;
- status: running, waiting for approval, validating, blocked, failed, completed or unknown;
- last heartbeat timestamp and age;
- tool currently executing (only from a real event);
- files changed and diff summary;
- tests last run, pass/fail/skip counts and exit code;
- memory/device budget for hardware tasks;
- blocker and required owner action;
- stop/cancel action only if the runtime exposes a safe cancellation mechanism.

If a field is not available, show `unknown` or `not exposed`; do not fill it from a guess.

### 6.2 Plan presentation

Render `MASTERPLAN.md` / work-item ledger as an interactive tree:

- phases and packages;
- dependency edges;
- status and gate state;
- acceptance criteria;
- files expected to change;
- evidence links;
- estimated resource envelope where meaningful;
- blockers and owner approvals.

Allow the user to open the original Markdown and inspect the exact plan. Edits to the plan must be explicit, versioned and recorded; never let a visual plan editor silently rewrite gates or status evidence.

### 6.3 Event stream

Append structured events for `plan_started`, `package_started`, `tool_started`, `tool_finished`, `test_started`, `test_finished`, `checkpoint_saved`, `approval_requested`, `approval_granted`, `blocker_created`, `branch_changed`, `commit_created` and `run_finished`.

Each event has a UTC timestamp, session/work-item ID, branch/commit, action, result and a redacted detail payload. Do not record tokens, prompts containing private data, environment secrets or full user data.

### 6.4 Agent UI hard gates

- A “running” indicator must be heartbeat-backed and time out to “unknown/stale”.
- Test badges must show real count and status; `SKIP` appears separately.
- The viewed plan must match the branch/commit or display a drift warning.
- A live diff must be scoped to the current worktree.
- Approval requests must describe exact effect, files, downloads, network destinations, storage, risk and rollback.
- Every control has a verified action and error state.

---

## 7. Compute architecture and kernel roadmap

Build around the existing HCS-Core / HCSIR / HCSCC / CPU / Vulkan architecture. First map what already exists and reuse working code. Do not rewrite the runtime just to produce a new architecture diagram.

### 7.1 Backend contract

All backends implement the same semantic contract for:

- device discovery and capability queries;
- buffers, offsets, alignment, memory type and lifetime;
- upload/download and host visibility;
- kernel creation, argument layout and dispatch;
- synchronization, events, flows and cancellation where supported;
- error mapping and device-loss handling;
- profiling/timestamps where supported;
- deterministic mode and numerical tolerance declarations.

A feature must report `native`, `translated`, `emulated`, `experimental`, `unsupported` or `not available`. Never report native performance or capability for an emulated path.

### 7.2 CPU backend

- Maintain a scalar reference path as the correctness oracle.
- Dispatch to AVX2/FMA only after CPUID/runtime feature detection.
- Add AVX-512 only when supported by the target CPU and justified by benchmarks.
- Use bounded thread pools, work stealing only when measured useful, cache-aware tiling and alignment-aware loads/stores.
- Test scalar vs SIMD parity for boundary sizes, tails, alignment, NaNs, infinities, signed zero, denormals and overflow behavior.
- Benchmark single-thread and multi-thread paths separately; record affinity, CPU power state, thread count and thermal conditions.
- Do not assume the Ryzen 7 7735HS is the current host. Use the actual inventory.

### 7.3 Vulkan backend

- Keep Vulkan loader/ICD discovery separate from device selection.
- Build a capability table per device: queue families, extensions, limits, subgroup operations, memory heaps/types, descriptor support, formats and optional features.
- Use the lowest common supported feature set as a fallback; enable advanced paths only after positive feature checks.
- Maintain clear shader source → compiler → SPIR-V → validation → pipeline creation provenance.
- Run SPIR-V validation (`spirv-val`) and appropriate shader compiler diagnostics for every built shader variant.
- Use Vulkan core validation during correctness testing; run best-practices and synchronization validation regularly; use GPU-assisted validation in a separate, slower diagnostic lane when supported.
- Add debug object names/labels and capture validation messages as artifacts.
- Exercise fence and timeline semaphore paths independently when available; do not leave fallback code untested.
- Test storage-buffer bounds, descriptor-index bounds, alignment, aliasing, barriers, pipeline lifetime, queue ownership and host/GPU visibility.
- Add device-lost recovery and clean teardown tests.
- Use a software Vulkan implementation only for functional CI coverage, never as evidence of physical GPU performance.

### 7.4 HCSIR and shader compiler

- Define a typed IR: signed/unsigned integer widths, booleans, floating-point widths, pointer/address-space model, vector types, layouts, memory semantics, barriers, subgroup operations and explicit unsupported values.
- Never lower an integer operation to `f32` or silently drop a modifier.
- Add parser/type-checker/verifier stages; make invalid IR impossible to pass to code generation.
- Keep IR serializer/deserializer versioned and fuzzable.
- Use deterministic compiler output and record compiler version, target capabilities and optimization passes.
- Preserve source locations for diagnostics.
- Make optimization passes semantics-preserving and differential-test them against unoptimized output.

### 7.5 Operator coverage roadmap

Implement and verify by family; do not mark a whole family complete because one example passes.

**Level 1 — numerical core:** copy/fill, vector add/sub/mul/div, scale, AXPY/AXPBY, FMA, dot, reductions, inclusive/exclusive scan, transpose, GEMV, GEMM.

**Level 2 — neural-network core:** softmax/log-softmax, layer norm, RMS norm, activation (ReLU/GELU/SILU), embedding/gather/scatter, positional encoding/rotary embedding, quantize/dequantize, tensor conversions and fused pointwise operations.

**Level 3 — AI inference:** attention building blocks, KV-cache operations, grouped-query attention, causal masks, sampling, top-k/top-p, batched matmul, convolution, im2col/col2im and image resize/normalization.

**Level 4 — diffusion/image:** noise/RNG with reproducibility, normalization, convolution variants, up/down sampling, attention blocks, VAE-related operations, image-format conversion and tiling.

**Level 5 — advanced compute:** atomics, subgroup collectives, shared/workgroup memory, cooperative scheduling or async copy only when the target device supports and tests them.

For every operator: CPU reference, CPU optimized path, Vulkan path, type/shape contract, random/property tests, edge cases, tolerance contract, benchmark, memory stress and unsupported-device behavior.

**Package R7–R9 acceptance:** operator catalog is generated from code/tests; all claimed variants pass CPU/Vulkan differential tests on actual devices; shader validation output is clean or each warning is justified; performance baselines are stored with raw data.

---

## 8. CUDA migration, Pascal compatibility and app-local DLL proxy

This section is deliberately staged. The long-term goal is to port as much useful Pascal-era CUDA functionality as possible, but “all CUDA” cannot be promised by creating a DLL with the same filename. CUDA includes a driver ABI, runtime ABI, PTX and machine binaries, streams/events/memory semantics, and separate libraries. Each surface needs its own implementation and conformance evidence.

### 8.1 Pascal inventory and target truth

NVIDIA's current legacy compute-capability table lists both Tesla P40 and Tesla P4 as compute capability 6.1. Confirm the exact installed hardware and driver locally; do not infer the device from an old note or model name.

For each NVIDIA GPU, record:

- exact PCI device ID, model and compute capability;
- driver version and CUDA driver API version;
- local CUDA Toolkit/NVCC/NVRTC versions;
- supported `--gpu-architecture` / `--gpu-code` targets from the installed toolchain;
- whether PTX JIT works on the installed driver;
- CUDA sample/deviceQuery results;
- actual available VRAM and power/thermal limits;
- whether the device is display-attached, compute-only, TCC/WDDM and its current process usage.

Treat `sm_61` as the confirmed Pascal target only after probing. Do not use the project’s historical “CUDA 12.x / not CUDA 13” note as a substitute for checking the exact toolkit, driver and current official compatibility notes.

### 8.2 CUDA compatibility tiers

Implement separate, explicit tiers:

**Tier A — source migration (`.cu` / CUDA C++):**

- Parse and type-check actual CUDA source using a compiler frontend where practical; regex-only rewriting is not sufficient for general C++.
- Translate supported constructs into HCSIR and emit a human-readable migration report.
- Keep an explicit per-statement coverage matrix and positive/negative tests.
- Unsupported templates, inline PTX, host callbacks, cooperative groups, device-side launch and unknown runtime APIs fail with file/line and remediation hint.
- Preserve a non-mutating original source and write converted files to a separate output directory.

**Tier B — PTX text import:**

- Parse PTX as a language with version, target, type, address-space, parameter, predicate, register, instruction and modifier semantics.
- Start with a declared scalar/vector subset; expand only after semantics and tests exist.
- Build a compatibility table for each PTX opcode, type, modifier and memory effect.
- Include `sm_61` target validation, address-space correctness, predication, signedness, saturation/rounding and exception semantics where relevant.
- Reject unsupported opcodes; never silently convert integer, memory or synchronization operations to another type/operation.
- Keep PTX versions separate from target architectures. A PTX ISA version accepted by the parser does not imply every opcode can be lowered to Vulkan.

**Tier C — selected CUDA Driver API compatibility:**

Build a C ABI shim only after a real dispatch engine is available. The first minimum test surface should be chosen from observed local workloads and may include:

- initialization/version/device enumeration;
- context create/destroy/current-context semantics;
- memory allocate/free and host/device copy;
- PTX module load and function lookup;
- kernel launch with grid/block/shared-memory/stream metadata;
- stream create/destroy/synchronize;
- event create/record/query/synchronize/elapsed-time;
- error codes, last-error behavior and device properties.

This is not automatically equivalent to the full Driver API. Define each exported symbol, supported argument shape, CUDA version range, semantics and test. Unsupported exports must return the correct non-success error; never return success with no work performed.

**Tier D — CUDA Runtime API compatibility:**

Runtime API (`cudaMalloc`, `cudaMemcpy`, `cudaLaunchKernel`, streams, events and related symbols) is a separate ABI surface, commonly consumed through a `cudart` DLL or static runtime. Do not assume an `nvcuda.dll` implementation alone replaces `cudart`. Implement and test each required import surface separately.

**Tier E — libraries:**

Prioritize real workloads and only then add compatible subsets for cuBLAS/cuBLASLt, cuRAND, NVRTC, selected cuDNN primitives, NPP and other libraries. Record ABI/API versions, numerical semantics, workspace needs and fallback. A library facade returning plausible output without equivalent execution is prohibited.

**Tier F — CUBIN/SASS/fatbin:**

- Inspect fatbin/ELF metadata and identify embedded PTX where present.
- If PTX is embedded, extract only through documented/legal tooling and route it through Tier B.
- If a fatbin contains only SASS/CUBIN for NVIDIA hardware, report that it cannot be executed natively by an AMD/Intel Vulkan backend.
- SASS-to-HCSIR reverse translation is a separate research project with a narrow instruction corpus and formal correctness tests. It is not a release promise.
- Never claim arbitrary Pascal CUBIN/SASS compatibility unless a real representative application corpus has been translated and passed independent conformance tests.

### 8.3 `nvcuda.dll` same-name proxy — safe design

A same-name DLL can be an application-specific compatibility mechanism, but it is also a powerful DLL-loading boundary. Windows DLL search and redirection rules can cause a local DLL to be loaded instead of the system/vendor DLL. Use that behavior only in a controlled, opt-in application sandbox.

Requirements:

1. **Never overwrite or replace** `%SystemRoot%\System32\nvcuda.dll`, driver-store files, NVIDIA installation files or registry DLL search settings.
2. Keep the implementation and build output named `hcsuda_nvcuda_proxy.dll` internally. Only create an app-local deployment copy named `nvcuda.dll` in an isolated per-application test directory when a user explicitly selects that application.
3. Do not deploy the proxy globally through PATH, system directories or a global environment variable.
4. Use a dedicated HCSUDA launcher/manifest with an explicit compatibility profile, original-app backup/restore and a one-click disable/rollback.
5. Before enabling, inspect the target PE imports and delay-load behavior, process architecture, dependent DLLs, expected CUDA ABI version and whether the application uses absolute-path loading or a protected/known DLL path.
6. Prove which DLL the process actually loaded using loader diagnostics/Process Monitor or an equivalent trace. If app-local redirection cannot be proven, do not enable the proxy.
7. Export only implemented and tested symbols. Preserve calling convention, struct packing, enum values, versioned symbol names and error behavior.
8. Maintain a symbol coverage manifest mapping `name → ABI version → status → implementation → tests → known limitations`.
9. Reject unknown calls safely. Do not fabricate success, device properties, compute capability, timing or resource handles.
10. Provide a kill switch and exact uninstall/restore test. Keep NVIDIA-driver passthrough available where the original NVIDIA device is intentionally selected.
11. Test with small, known-good applications in a disposable copy/VM before touching any user application directory.
12. Do not disable SafeDllSearchMode or change global DLL search behavior. Use documented, application-local isolation mechanisms and verify behavior on supported Windows versions.

**Important boundary:** an app-local `nvcuda.dll` does not replace CUDA runtime and math libraries, and does not translate SASS by itself. Some applications also load the driver by absolute path or expect NVIDIA-specific features unavailable through Vulkan. Such applications remain unsupported until separately proven.

### 8.4 Pascal workload corpus

Build a licensed, versioned local conformance corpus with small sources and reproducible outputs for:

- CUDA sample vector add, SAXPY, reduction, matrix multiplication and scan;
- PTX scalar arithmetic and memory access;
- pointer arithmetic, offsets and alignment;
- shared memory and barriers where in scope;
- atomic operations and memory ordering where in scope;
- streams/events and asynchronous copies;
- module load/JIT where supported;
- error handling, unsupported features and device-loss paths;
- at least one representative inference workload and one small math/library workload.

First run the corpus on the actual NVIDIA Pascal hardware/toolchain as a native baseline where available. Then compare HCSUDA output against the native result and CPU oracle. Record exact toolkit, driver, GPU, compiler flags and hashes. Do not commit proprietary NVIDIA binaries, toolkit files or user-installed DLLs; record metadata and use redistributable samples only.

### 8.5 Game and graphics claims

Do not treat “CUDA support” as a generic way to run games. Most game rendering is built on graphics APIs such as Direct3D or Vulkan, while CUDA is a compute API used by particular workloads and middleware. A CUDA driver shim cannot by itself translate a Direct3D renderer, Vulkan graphics pipeline, OptiX ray-tracing path or proprietary game integration.

For game-adjacent visuals, build distinct verified integration paths:

- HCSUDA Vulkan compute kernels for post-processing/AI compute where a defined interop path exists;
- Vulkan graphics/compute sample applications with their own shader pipelines;
- later, an explicitly scoped Direct3D/Vulkan interop or translation study if there is a concrete supported target and test harness.

Do not promise compatibility with every game, anti-cheat system, DRM, injector, overlay or graphics stack. Do not bypass anti-cheat or DRM protections.

**Package R10–R13 acceptance:** source and PTX test matrix expanded with honest statuses; selected Driver/Runtime symbols have real dispatch and independent tests; app-local proxy is opt-in and rollback-tested; native Pascal baselines exist; all unimplemented CUDA/library/binary areas remain explicitly unsupported.

---

## 9. LLM, diffusion and training — separate real-workload lanes

Use known upstream engines as baselines where that is more reliable than inventing a second complete inference stack. HCSUDA should own orchestration, hardware selection, memory admission, local API, logs, metrics, UX and its own verified kernels. Any upstream runtime must be pinned, licensed and identified in reports.

### 9.1 LLM inference

Test CPU and Vulkan separately on each physical GPU where the model fits the computed memory budget.

For each run, record:

- model repository, exact commit/revision, filename, license and SHA-256;
- architecture, parameter count, quantization, tokenizer and context configuration;
- prompt token count, generation token count, batch/microbatch, threads and context size;
- backend, exact device, driver, runtime/library commit and offloaded layer count;
- time to first token (TTFT), prompt prefill tokens/s, decode tokens/s, total time and output token count;
- peak VRAM, shared/UMA allocation, host RAM, page mappings and disk read volume;
- warm-up count, measured repetitions, median, p95, standard deviation and raw JSON;
- seed, prompt set, output sample and failure reason.

Use at least three workload tiers where the detected hardware makes them safe: tiny smoke model, medium representative model and largest model that fits a conservative memory cap. Do not assume 70B/120B targets fit; calculate and prove capacity. Compare HCSUDA orchestration against a pinned upstream runtime on identical model, quantization, context, device and driver.

### 9.2 Diffusion/image generation

Use a pinned upstream implementation as baseline and an HCSUDA Vulkan/CPU path only where supported operators exist.

Record:

- model/checkpoint revision, license and digest;
- text encoder, VAE, scheduler, sampler, steps, guidance, resolution, precision and seed;
- backend/device, memory peaks and host mapping;
- cold-start time, first-image latency, images/minute and per-stage timing;
- output artifact hashes and quality review; numerical/perceptual metrics must not substitute for visual inspection.

Start with a small supported pipeline. Add SD 1.5/SDXL or larger architectures only after memory and operator support are verified. No hidden model downloads.

### 9.3 Training and fine-tuning

Training must be genuine, reproducible and checkpointed. Separate fixture/self-test, synthetic-data experiment and real-data/model training in every report.

Minimum training evidence:

- exact base model, dataset source/license/revision/hash and tokenizer;
- split manifest and leakage checks;
- model architecture and trainable parameter count;
- objective/loss definition, optimizer, scheduler, LR, precision, seed and batch/sequence lengths;
- finite forward/backward, gradients, optimizer updates and loss curve;
- validation/held-out metrics and baseline comparison;
- checkpoint atomicity, resume determinism and export/reload parity;
- peak RAM/VRAM, throughput, wall time and failures.

Start with a tiny, bounded LoRA or operator-level training run. Do not promote a model solely because training completes or synthetic loss decreases. Model quality needs a held-out task benchmark and a human-readable model card.

### 9.4 Memory admission and previous OOM blocker

The public repository records a previous 9B Vulkan full-offload OOM on a Ryzen 7 7735HS / Radeon 680M UMA host, and explicitly requires a bounded memory plan plus owner approval before retry. This restriction remains active until the owner explicitly revises it with current hardware evidence.

A separate NVIDIA P40 may offer a different capacity envelope, but that does not make an earlier failed run safe on another device or host. Measure each device's available memory and workload memory independently. For multi-GPU tests, do not assume heterogeneous cards can pool memory transparently.

### 9.5 Benchmark integrity

- Separate kernel microbenchmarks, inference, image generation, training and end-to-end app latency.
- Use warm-ups plus repeated trials; preserve raw logs and machine metadata.
- Report median, p95, variance and failures; include cold and warm runs where useful.
- Do not compare CPU wall-clock submit-and-wait against GPU timestamps as if they were identical timing domains.
- Do not compare different models, quantizations, contexts, batch sizes or driver versions without clearly saying so.
- No fabricated baseline, speedup, throughput or power result.
- A regression threshold is fixed in advance and cannot be changed by the implementation agent to hide a slowdown.

**Package R14 acceptance:** at least one fully reproducible CPU LLM baseline and one physical-GPU baseline where memory allows; one diffusion smoke benchmark; one bounded genuine training run where compute/memory permits; raw files and complete metadata; otherwise precise blockers.

---

## 10. Verification matrix: code, runtime, UI, hardware and VM

A “test passed” statement must identify the target and scope. No single CI job can prove every platform or GPU.

### 10.1 Code and API QA

- CMake configure/build for each supported compiler and preset.
- C++ unit, integration, C ABI and installer tests.
- Rust `cargo test --workspace`, `cargo fmt -- --check`, `cargo clippy --workspace --all-targets -- -D warnings`.
- Python unit, type/lint and package smoke tests.
- Node/UI lint and type tests where applicable.
- OpenAPI schema and REST integration tests.
- MCP protocol tests: initialization, tool discovery, schema validation, error responses, cancellation/timeouts, least-privilege denial and log redaction.
- Fuzz parser/IR/PTX/import boundaries and malformed API requests.
- `git diff --check`, secrets scan, dependency/license/SBOM checks and reproducible version-manifest checks.

### 10.2 UI / visual QA

For each application and major route, test:

- dark and light theme;
- desktop, tablet and phone widths;
- high-DPI scaling and resizing;
- reduced motion;
- keyboard-only and screen-reader labels;
- empty/loading/error/offline/permission-denied/busy/success states;
- full primary journey (not screenshot-only);
- focus order and visible focus;
- localization and long strings;
- no clipping, horizontal overflow, overlap, broken scroll, invisible controls or console errors.

Use Playwright visual snapshots with deterministic viewport, browser, OS, fonts, DPR, theme, locale, time zone, reduced motion, animations disabled and stable test data. Use per-platform baselines; do not compare Windows and Linux raster output as if pixel-identical. Use ARIA snapshots and automated accessibility scanning, but manually review keyboard and screen-reader behavior too.

When a visual diff fails:

1. Attach expected/actual/diff images.
2. Identify whether the difference is intended, environment drift, dynamic content or regression.
3. Fix the underlying cause.
4. Update baselines only after independent visual review and a documented reason.
5. Never raise global pixel-difference thresholds to hide widespread regressions.

### 10.3 Windows VM QA

Use disposable, clean Windows 11 VMs to verify:

- installation without developer toolchains installed;
- first launch and Vulkan loader/ICD discovery;
- CPU-only mode and Vulkan mode separately;
- install/upgrade/repair/uninstall;
- missing GPU/driver and unsupported GPU messages;
- offline launch and logs;
- app-local CUDA proxy install/disable/rollback in an isolated test application;
- no changes to System32, driver store, global DLL path or registry search settings;
- signing/SmartScreen behavior and package hashes.

Record VM image/build, snapshot ID, hardware virtualization settings, attached GPU/3D acceleration and whether GPU passthrough is real. A VM without physical GPU passthrough can test installation/UI/CPU paths, not physical GPU performance.

### 10.4 Physical hardware QA

Minimum candidate matrix (only mark passed when the device was really tested):

- AMD Radeon 680M / Ryzen 7 7735HS, if still available;
- NVIDIA Tesla P40, if detected;
- NVIDIA Tesla P4, if detected;
- Quadro P400 or other Pascal card, if detected;
- at least one Intel Vulkan GPU before claiming broad Intel support;
- additional Vulkan devices discovered by inventory.

For each: device identity, driver, Vulkan version, extension set, memory budget, supported paths, test counts, benchmark artifacts and known issues. Never label one vendor's device as representative of all Vulkan hardware.

### 10.5 Android QA

- Build APK from a pinned toolchain.
- Run automated smoke/navigation tests in an emulator.
- Test permissions, background/foreground, process death, reconnection, offline state and rotation/resizing.
- Capture emulator screenshots and accessibility tree.
- Test one physical device for physical-device claims.

### 10.6 Test status vocabulary

- `PASS`: executed on the named target and verified against expected behavior.
- `PARTIAL`: some but not all required cases passed; list remaining cases.
- `BLOCKED`: required capability/input unavailable or safety/resource gate prevents execution.
- `SKIP`: intentionally not run; show reason and count.
- `NOT_RUN`: no evidence of execution.

Skipped UI suites must be reported as skipped, never counted in passed totals. A software GPU result must say software renderer. A VM screenshot must say VM. A browser screenshot must say browser.

---

## 11. Tooling to install or reuse

First inventory what is already installed. Install only missing tools needed for the next approved work packet. Prefer project-local pinned versions and avoid system-wide driver changes.

### 11.1 Build and compiler

- CMake + Ninja or current supported generator;
- pinned MSVC Build Tools and/or MinGW toolchain according to existing presets;
- Rust stable toolchain and `rustfmt`/`clippy` components;
- Python venv + pinned requirements/lock;
- Node LTS + lockfile + Playwright browser revision for UI testing.

### 11.2 Vulkan / shader diagnostics

- Vulkan SDK and loader tools;
- `vulkaninfo` for read-only capability report;
- `glslc` and/or `glslangValidator` as chosen by current build;
- SPIR-V Tools (`spirv-val`, `spirv-dis`, `spirv-opt`);
- Khronos validation layers and Vulkan Configurator where available;
- optional GPU profiling tools appropriate to the detected vendor.

Run validation in separate modes to manage overhead: core validation, synchronization validation, best-practices validation and GPU-assisted validation. Record the tool version and overhead; do not run all heavy instrumentation in performance benchmarks.

### 11.3 NVIDIA / CUDA inspection

Only when NVIDIA hardware and driver are present:

- `nvidia-smi`;
- CUDA Toolkit/NVCC/NVRTC as required by the chosen compatibility tests;
- CUDA samples/`deviceQuery`/simple test binaries;
- `cuobjdump` and `nvdisasm` for inspection if licensed and available;
- Nsight tools for profiling where compatible with the card/driver/toolkit.

Do not install an incompatible toolkit over the existing CUDA driver. Check Pascal target support against the exact toolkit release notes first. Do not copy vendor DLLs or redistributable components into source control.

### 11.4 UI and Android

- Playwright + pinned browser binaries;
- accessibility scanner such as axe-core;
- Windows UI automation appropriate to the actual desktop shell;
- Android SDK/build-tools/platform and ADB;
- an emulator image pinned by API level;
- image-diff tooling for screenshots.

### 11.5 Benchmarking

- a stable raw JSON format and schema validator;
- system monitor/telemetry capture with privacy minimization;
- optional Tracy or vendor profiler only after license/version review;
- upstream `llama.cpp` benchmark tooling as a baseline, pinned to a commit;
- stable diffusion benchmark harness for the exact pinned implementation.

A tool is not “installed and working” merely because a package manager reports success. Run its `--version`, smallest smoke test and license/SBOM recording.

---

## 12. Local-first execution phases and work packages

Execute one package at a time unless two packages are provably read-only and independent. Each package must end in a checkpoint.

| Phase | ID | Work package | Hard acceptance |
|---|---|---|---|
| 0 | V28-000 | Repo/branch/plan/release reconciliation | branch ownership, current SHA, active plan and conflicting ledgers resolved or blocked |
| 0 | V28-001 | Local hardware/toolchain inventory | redacted profile for every detected GPU/CPU; no system changes |
| 1 | V28-010 | SOTA research and ADRs | dated source matrix, dependency/license decisions, architecture decisions |
| 1 | V28-011 | Full UX/screen/route audit | screen inventory and ranked issue backlog |
| 1 | V28-012 | Active agent/plan observability spec | truthful status source, event schema, approval and plan-view contract |
| 2 | V28-020 | Design system and visual identity | tokens, components, SVG logo suite, light/dark and accessibility proof |
| 2 | V28-021 | Windows Studio/Desktop UX | core journeys and responsive/high-DPI/keyboard tests |
| 2 | V28-022 | Web Studio UX | phone/tablet/desktop flow and accessibility tests |
| 2 | V28-023 | SHWTY Mobile UX | Material 3 adaptive layouts, emulator tests, physical test if device available |
| 2 | V28-024 | Agent plan/activity view | branch/plan/checkpoint/heartbeat/diff/approval UI backed by actual state |
| 3 | V28-030 | CPU backend correctness/performance | scalar oracle, SIMD dispatch, differential tests and benchmarks |
| 3 | V28-031 | HCSIR/HCSCC typed IR and SPIR-V QA | type safety, validation, source provenance and compiler differential tests |
| 3 | V28-032 | Vulkan runtime hardening | core/sync/best-practice/GPU-AV diagnostics; memory and device-loss tests |
| 3 | V28-033 | Operator family expansion | each claimed operator has CPU/Vulkan tests, capability gate and benchmark |
| 4 | V28-040 | CUDA/Pascal machine corpus | actual NVIDIA hardware/toolkit probe and native baselines where available |
| 4 | V28-041 | CUDA source migration | typed source coverage and fail-closed translator tests |
| 4 | V28-042 | PTX import expansion | per-opcode/type/modifier conformance matrix, `sm_61` only where validated |
| 4 | V28-043 | Driver API dispatch subset | actual tested contexts, memory, modules, launch, streams and events |
| 4 | V28-044 | Runtime API and libraries | only workloads justified by corpus; no success stubs |
| 4 | V28-045 | App-local nvcuda proxy prototype | isolated per-app, loader-proven, opt-in, disable/rollback tested |
| 4 | V28-046 | CUBIN/SASS/fatbin boundary | metadata/PTX extraction proof; unsupported binaries clearly identified |
| 5 | V28-050 | Kernel benchmark suite | repeatable CPU/Vulkan raw records on all available physical devices |
| 5 | V28-051 | LLM inference suite | CPU baseline + GPU runs only within verified budgets; TTFT/prefill/decode metrics |
| 5 | V28-052 | Diffusion suite | pinned model/runtime, reproducible image/quality review and latency/memory data |
| 5 | V28-053 | Training suite | small genuine run, held-out evaluation, checkpoint/resume and resource proof |
| 5 | V28-054 | End-to-end compatibility demos | real apps/samples on native baseline and translated path; unsupported cases reported |
| 6 | V28-060 | Clean Windows VM/package QA | install/upgrade/repair/uninstall/offline tests and hashes |
| 6 | V28-061 | Cross-platform QA | Linux/Android/Web only where build/target exists and evidence is real |
| 6 | V28-062 | Security/supply-chain/API/MCP audit | secrets, dependency, license, SBOM, API auth and MCP least privilege pass |
| 7 | V28-070 | Final local hard-gate sweep | all release-critical local gates on exact final tree |
| 7 | V28-071 | New README and docs | every feature/status/benchmark/screenshot agrees with final evidence |
| 7 | V28-072 | Version/package/release candidate | artifacts, checksums, manifest and clean install validated; owner review |
| 8 | V28-080 | Optional cloud stage | only after local gates; static/demo deployment matches release commit; no private data |
| 8 | V28-081 | Final PR/release handoff | reviewable diff, exact branch/SHA, gates, blockers and next steps |

### 12.1 Phase exit rule

A later phase cannot mask an earlier failure. If a Phase 3 kernel correctness gate fails, do not proceed to large model claims. If a CUDA Driver API dispatch gate fails, do not deploy an `nvcuda.dll` proxy. If local package QA fails, do not deploy a cloud demo as though the native product were ready.

---

## 13. Hard gates — release cannot proceed around these

### G0 — Repository integrity

- No lost user diff.
- One selected active branch/plan.
- HEAD, remote and tag facts reconciled.
- No stale plan marked active without evidence.

### G1 — Hardware truth

- All detected devices inventoried.
- Memory budgets and driver/toolchain compatibility recorded.
- No hidden driver/system modifications.

### G2 — Product UX

- All primary journeys have real behavior.
- No dead buttons, fake charts, placeholder metrics or silent errors.
- Responsive desktop/tablet/mobile states verified for applicable targets.
- Keyboard, focus, accessibility and reduced motion gates pass.

### G3 — CPU/Vulkan runtime

- CPU reference correctness remains green.
- CPU optimized variants pass differential tests.
- Vulkan validation and synchronization checks pass on tested devices.
- SPIR-V validation passes for all shipped shader variants.
- Unsupported feature paths fail safely.

### G4 — CUDA migration truth

- Per-symbol and per-opcode compatibility matrix updated.
- No silent lowering of unsupported integer, memory or synchronization semantics.
- Driver/runtime APIs tested with real dispatch.
- No global `nvcuda.dll` replacement or system driver mutation.
- App-local proxy cannot become enabled without a proven application/loader test and rollback.

### G5 — AI workload truth

- LLM, diffusion and training reports identify exact models, licenses, revisions, checksums, runtime commits, devices and configurations.
- Peak memory is measured and within the approved cap.
- Quality/correctness outputs are inspected; speed claims have raw data.
- No model is marked trained/ready based solely on a fixture.

### G6 — Test and evidence truth

- No `SKIP` counted as `PASS`.
- Every test report has exact command, environment, exit code and counts.
- CI/VM/software-GPU/physical-GPU scopes are distinct.
- Raw benchmark JSON and screenshot diffs are stored and linked.

### G7 — Security and supply chain

- No secrets in code, logs, screenshots, MCP config or release.
- Dependencies pinned and licensed; SBOM and notices current.
- API binds loopback by default and enforces authentication/roles.
- MCP has narrow tool permissions and redaction.
- Installer and proxy are reversible; no system driver replacement.

### G8 — Local build and packaging

- Required supported local builds pass on final commit.
- C++/Rust/Python/Studio/Android packages pass only the targets claimed.
- Installer clean-VM lifecycle tests pass.
- SHA-256 manifest verifies all release assets.

### G9 — Documentation and README

- README regenerated from final evidence and current status.
- Every screenshot has platform/scope, dimensions, theme and date.
- Every benchmark links to raw data and exact machine/runtime.
- Limitations and unsupported CUDA surfaces are visible near claims.
- Version, commit, release, branch, test counts and checksums agree across docs.

### G10 — Cloud, optional and last

- All applicable local gates G0–G9 pass first.
- Deployment commit equals the reviewed release commit.
- A real HTTP fetch returns expected content.
- No models, prompts, local diagnostics or personal data are uploaded.
- Deployment result and rollback path recorded.

### G11 — Owner release decision

The owner reviews the final summary, unresolved blockers, release artifacts and product claims. The agent may prepare a release candidate but cannot self-approve it.

---

## 14. README and documentation rebuild

Rewrite README only after the final local implementation and benchmark gates pass. Keep the first screen focused:

1. One-sentence product definition.
2. Honest supported-platform/backend statement.
3. Current release/status badge that matches the actual GitHub release.
4. A small visual overview with current, annotated, correctly labelled screenshots.
5. Quick start and prerequisites.
6. What works today, with links to proof.
7. CUDA compatibility tier summary and clear unsupported cases.
8. CPU/Vulkan architecture.
9. LLM/diffusion/training status with exact tested workloads.
10. API/MCP/CLI reference.
11. Hardware matrix and benchmark methodology.
12. Build/test instructions.
13. Security, privacy, licensing and third-party notices.
14. Known limitations, failures and roadmap.

Create/update:

- `docs/v28/STATUS.md` — current state;
- `docs/v28/GATES.md` — gate ledger;
- `docs/v28/FAILURES.md` — exact blockers;
- `docs/v28/DECISIONS.md` — ADR summary;
- `docs/v28/EVIDENCE_INDEX.md` — evidence index;
- `docs/v28/HARDWARE_PROFILE.json` — redacted inventory;
- `docs/v28/UI_UX_AUDIT.md` and `docs/v28/VISUAL_QA.md`;
- `docs/v28/CUDA_COMPATIBILITY.md` and symbol/opcode CSV/JSON;
- `docs/v28/BENCHMARKS.md` plus raw JSON;
- `docs/v28/RELEASE_CHECKLIST.md` and checksums.

Do not hardcode line counts as quality gates. Require completeness, valid links, version consistency and proof coverage instead.

---

## 15. Final handoff format

The final report must state:

- exact base and final commit SHA;
- branch and PR URL, if created;
- whether a live agent session was observed or not exposed;
- files added/changed and diff summary;
- builds and tests run, including pass/fail/skip/not-run counts;
- GPUs/CPUs/VMs/physical devices actually tested;
- Vulkan devices and extensions actually verified;
- CUDA symbols/opcodes/APIs actually implemented and tested;
- LLM/diffusion/training model revisions, configs, metrics and memory peaks;
- installer/desktop/mobile/UI status;
- raw evidence paths and SHA-256 values;
- release/cloud state, if authorized;
- remaining blockers with owner inputs;
- explicit statement of what was not tested.

Do not use “perfect”, “bug-free”, “all GPUs”, “full CUDA”, “all Pascal”, “production-ready” or “stable” unless the corresponding gate and owner decision actually justify the term.

---

## 16. Research references (checked 2026-12-10; re-check current revisions before implementation)

### Agent harness, planning and verification

- MCP specification authorization security considerations (2026-07-28): https://github.com/modelcontextprotocol/modelcontextprotocol/blob/main/docs/specification/2026-07-28/basic/authorization/security-considerations.mdx
- MCP security best practices (2026-07-28): https://github.com/modelcontextprotocol/modelcontextprotocol/blob/main/docs/docs/2026-07-28/tutorials/security/security_best_practices.mdx
- OpenAI Codex best practices: https://learn.chatgpt.com/guides/best-practices
- OpenAI Codex `AGENTS.md` configuration: https://learn.chatgpt.com/docs/agent-configuration/agents-md
- OpenAI Cookbook — Iterating Development Workflows with Codex (2026-08-03): https://developers.openai.com/cookbook/examples/codex/iterating-development-workflows-with-codex
- OpenAI — Rethinking skills and prompts for GPT-6 Astra (2026-09-11): https://developers.openai.com/blog/rethinking-skills-and-prompts-for-gpt-6-astra
- OpenAI API — Multi-agent: https://developers.openai.com/api/docs/guides/agents-api/multi-agent
- Anthropic — Claude Code best practices: https://www.anthropic.com/research/claude-code-best-practices
- Anthropic — Claude Code power-user tips: https://support.claude.com/en/articles/14554000-claude-code-power-user-tips
- GitHub Copilot — AGENTS.md and repository instructions: https://docs.github.com/en/copilot/how-tos/use-copilot-agents/use-code-review
- Reference agent harness checklist: https://github.com/DenisSergeevitch/agents-best-practices

### UI, accessibility and visual QA

- Microsoft WinUI NavigationView: https://learn.microsoft.com/en-us/windows/apps/design/controls/navigationview
- Microsoft Windows responsive design: https://learn.microsoft.com/en-us/windows/apps/design/layout/responsive-design
- Microsoft WinUI productivity design guidance: https://learn.microsoft.com/en-us/windows/apps/get-started/line-of-business/design-for-lob
- W3C WCAG 2.2: https://www.w3.org/TR/WCAG22/
- Playwright visual comparisons: https://playwright.dev/docs/test-snapshots
- Playwright accessibility testing: https://playwright.dev/docs/accessibility-testing
- Playwright ARIA snapshots: https://playwright.dev/docs/aria-snapshots
- Android adaptive window size classes: https://developer.android.com/develop/adaptive-apps/guides/use-window-size-classes
- Android adaptive layouts: https://developer.android.com/design/ui/mobile/guides/layout-and-content/adapt-layout

### Vulkan and shader validation

- Khronos Vulkan Validation Layers — best practices: https://github.com/KhronosGroup/Vulkan-ValidationLayers/blob/main/docs/best_practices.md
- Khronos Vulkan Validation Layers — synchronization validation: https://github.com/KhronosGroup/Vulkan-ValidationLayers/blob/main/docs/syncval_usage.md
- Khronos Vulkan Validation Layers — GPU-assisted validation: https://github.com/KhronosGroup/Vulkan-ValidationLayers/blob/main/docs/gpu_validation.md
- Vulkan Samples build/validation options: https://docs.vulkan.org/samples/latest/docs/build.html
- llama.cpp Vulkan build instructions: https://github.com/ggml-org/llama.cpp/blob/master/docs/build.md

### CUDA and Pascal migration

- NVIDIA legacy GPU compute capability table (P40 and P4 listed as CC 6.1): https://developer.nvidia.com/cuda/gpus/legacy
- ROCm HIPIFY: https://github.com/ROCm/HIPIFY
- ROCm HIP porting guide: https://rocm.docs.amd.com/projects/HIP/en/latest/how-to/hip_porting_guide.html
- ZLUDA project (reference architecture; check its current compatibility and license before considering use): https://github.com/vosen/ZLUDA
- Windows DLL search order: https://learn.microsoft.com/en-us/windows/win32/dlls/dynamic-link-library-search-order
- Windows DLL redirection: https://learn.microsoft.com/en-us/windows/win32/dlls/dynamic-link-library-redirection
- Windows DLL security: https://learn.microsoft.com/en-us/windows/win32/dlls/dynamic-link-library-security

### AI runtime and benchmarking

- llama.cpp build/backend docs: https://github.com/ggml-org/llama.cpp/blob/master/docs/build.md
- llama.cpp benchmark tool: https://github.com/ggml-org/llama.cpp/tree/master/tools/llama-bench
- stable-diffusion.cpp upstream: https://github.com/leejet/stable-diffusion.cpp

> Research links are starting points, not proof that a dependency is suitable or that HCSUDA already supports the feature. Before integration, pin the exact upstream revision, inspect its current documentation and license, and add local evidence.

---

---

# Part B — V28.1 Research-Backed Amendment (2026-12-10T21:55Z)

This Part B does not erase the original V28 waves. It reconciles them with the **actual repository state**, three web-search waves, and a systematic open-question scan. Where Part A and Part B disagree, Part B wins; where Part B and `docs/STATUS_CURRENT.md` disagree on published release facts, `STATUS_CURRENT.md` wins.

## 17. Authority and repository truth (P0)

| ID | Conflict | Resolution |
|---|---|---|
| R-01 | `AGENTS.md`, `MODEL_TO_DIFFUSION.md`, `docs/dlm/STATUS.md`, `docs/v29/STATUS.md` and this plan each claim authority | Order: Owner request → this file (V28.1 active plan) → `AGENTS.md` (rules) → `docs/STATUS_CURRENT.md` (published state) → `docs/v29/*` (current ledger) → historical plans. `AGENTS.md:4` branch `567b06b` and `AGENTS.md:6` pointer to v16.0.1 patch are stale and must be updated. |
| R-02 | `docs/dlm/MODEL_CONTRACT.md:22,36,58` says teacher Safetensors `downloaded:false` but GGUF/student `downloaded:true`; `models/` has **no** GGUF/Safetensors | Filesystem wins. No model artefact is present. All pretrained-model training stays owner-gated; B-001 was correctly marked SUPERSEDED only for *plans*, not for files on disk. Correct the ledger. |
| R-03 | `crates/hcsuda-rt/tests/ffi_smoke.rs:60` hard-codes version `15.0.0`; product is `16.0.2` | Fix the assertion to read `HCS_VERSION_STRING` from `include/hcsuda/hcsuda_version.h`; add `hcsuda-rt` to CI Rust jobs. |
| R-04 | V27/V28 ledgers still show G-RELEASE/G-MAIN/G-CLOUD `PENDING` | Historical at their checkpoint; current truth is `docs/v29/GATES.md` with published v16.0.2. |
| R-05 | `docs/dlm/STATUS.md:8-9` calls branch `feat/v24-model-factory-dlm-diffusion@b64deb0` active | Stale; update to current branch/ref. |
| R-06 | Part A requires six `docs/v28/*` audit artefacts that do not exist | Create them in V28.1-003…008 with real measurements, not placeholders. |
| R-07 | `vocab=250112` vs `248320` | Student tensor inventory (`docs/dlm/evidence/student_safetensors_tensors.json:70`) and `ARCHITECTURE_INVENTORY.md:25` give 248320 for the 0.8B student; 250112 is the plan's earlier assumption. Declare 248320 authoritative for the student and keep 250112 historical. |
| R-08/R-09/R-10 | stale counts, stale Y-10 comment, stale patch pointer in AGENTS | Reconcile in the same patch as R-01. |

Current git/version truth for Part B: published stable `v16.0.2`, tag object on commit `73774cbe66a3cb5188e4638e5c9b670db1f57720`; last pushed docs-only commit `08fe43d` is newer than the tag; hosted CI run `48651425614` success; Vercel alias `dpl_Jm1wmaxT6Y3HVkAnGKEPT27nymYM` HTTP 200.

## 18. Web-search wave 1 — agent instructions, MCP security, durable loops

| Source / finding | Decision for V28.1 |
|---|---|
| `AGENTS.md` best practices: keep instructions short, progressive disclosure, concrete commands, explicit boundaries, no invented scope; version the contract | This Part B is appended, not substituted; every new gate names a command and an evidence path. |
| MCP spec 2026-07-28: tools are explicitly allowlisted, least privilege, dynamic consent, resource limits, audit events; OAuth must be user-initiated | `hcsmcp`/REST: never auto-start OAuth, keep loopback default, token on every endpoint, record tool allowlist in `docs/v28/RELEASE_CHECKLIST.md`; no new remote MCP URLs. |
| Claude Code / Codex practice: durable checkpoints, bounded loops, plan mode, isolated subagents, three attempts then blocker | Already in V28 rails; add explicit `last_reviewed` and `next_single_action` to every new audit artefact. |
| OpenAI/Anthropic agent-harness guidance: separate proposer from evaluator, holdout immutable, non-regression before promotion | Bind `tools/hcsagent/core.py:71-79` `proposer_diff()` into the v2 bench run path; gates/tests read-only during a run. |

## 19. Web-search wave 2 — visual, a11y, Vulkan, Android

| Source / finding | Decision |
|---|---|
| WCAG 2.2: focus not obscured, focus appearance, target size ≥24×24, dragging alternative | `docs/v28/UI_UX_AUDIT.md` must list severity-ranked violations against these SCs, not just colour contrast. |
| Playwright: two identical captures, `animations:'disabled'`, `caret:'hide'`, `stylePath`/`mask`, platform-specific baselines, ARIA snapshots | V27 shots stay but are labelled "no committed comparator"; V28.1 adds masked ARIA `--check` and per-viewport `last_reviewed`. |
| Vulkan validation: GPU-assisted validation and synchronization validation catch sync/use-after-free that CPU-side checks miss; no timestamps on P400 | Keep wall-clock benchmarks honestly named; add a validation-events section to `HARDWARE_PROFILE.json` and never claim kernel-only timing. |
| Android window size classes: compact <600dp, medium 600–839dp, expanded 840–1199dp; use `currentWindowAdaptiveInfoV2`; resizable/foldable/tablet emulators | Studio/mobile proof must include compact/medium/expanded and the AVD must be labelled AOSP-only; no phone-QA claim. |
| Material 3 adaptive navigation: navigation bar → rail on larger widths; list-detail at expanded | `UI_UX_AUDIT.md` checks those canonical layouts against current app; missing controls become P1 issues, not PASS. |

## 20. Web-search wave 3 — CUDA/Pascal, portability layers, benchmarking

| Source / finding | Decision |
|---|---|
| NVIDIA: CUDA 13 removes offline compilation and libraries for <CC7.5 (Maxwell/Pascal/Volta); CUDA 12.9 is the final toolkit for sm_61; driver R580 LTS supports pre-7.5 until mid-2028 | Keep `cuda-api-matrix.md` pin: PTX text `sm_61` allowed, **no** CUDA 13 nvcc build, no CUBIN/SASS, torch 2.7.1+cu126. |
| PyTorch: cu128 builds (2.8+) drop Pascal sm_60/61; current cu126 window remains the last Pascal wheel family | No wheel upgrade; no community wheel; stdlib/torch-CPU fallback stays pinned. |
| HIPIFY: `hipify-perl` regex vs `hipify-clang` AST; both fail on inline PTX, warp-size 32 assumptions and build scripts; `--examine` first; numeric validation required | `docs/v28/CUDA_COMPATIBILITY.md` records HIPIFY as source-migration reference only; no binary translation claim. HCSIR forbids inline PTX execution. |
| ZLUDA: AMD RX 5000+ only, no Intel currently, preview builds, no legal certainty from source licence alone, DLL injection; not a generic CUDA substitute | Record as out-of-scope; do not install or use for HCSUDA gates. |
| llama.cpp `llama-bench`: pp512 vs tg128 separate; excludes tokenization and sampling; repeats ± stddev; Flash Attention changes depth behaviour; TTFT dominates long prompts | `docs/v28/BENCHMARKS.md` must state pp/tg, quant, build, flags, repeats, stddev and that no server/HTTP/TTFT is measured. Never quote a single tok/s as "speed". |
| SCALE/SYCL: source port to Intel requires SYCL; ZLUDA doesn't provide Intel support | A3 stays owner-gated; no Intel claim without native build. |

## 21. Open-question register integrated from repo (P0/P1)

| ID | Question / gap | Package |
|---|---|---|
| R-01/R-03 | authority order + stale version assertion | V28.1-001 |
| R-02 | no model files on disk | V28.1-002 |
| R-06 | six missing V28 audit artefacts | V28.1-003…008 |
| H-01 | no `HARDWARE_PROFILE.json`; Tesla P40 presence unproven | V28.1-003 |
| H-02/H-03/H-04 | RAM/UMA conflict, no MSVC/no nvcc | V28.1-003 + V28.1-009 |
| C-01 | HCSIR barrier lowering "not implemented"; no integer/atomic/subgroup/matrix | V28.1-010 (document + fail-closed tests) |
| C-02/C-03/C-04 | built-in operator catalogue, no timestamp queries, descriptor/heap limits | V28.1-011 |
| C-05/C-06 | DLM Vulkan parity pending; validation CI `continue-on-error:true` | V28.1-012 |
| P-01 | `cudaLaunchKernel` + always-success stubs | V28.1-013 (BLOCKED with exact plan, no fake) |
| P-02/P-03/P-04 | atomics unsupported, CUBIN/SASS never, proxy protocol undecided | V28.1-009 |
| A-01/A-02 | B-006 WSL path, Q-NEW-01 llama.cpp diffusion proof | V28.1-014 (remain OPEN with blocker) |
| A-03/A-04/A-05 | DLM-008 wrapper pending, all quality gates pending, two non-equivalent training backends | V28.1-015 |
| S-01/S-02/S-07 | A1/A2/A3, social-preview upload, no private-data/rollback proof | V28.1-016 |
| S-03/S-04/S-05/S-06 | REST same-user boundary, MCP tool count 7 vs 12, MCP spec drift, LAN TLS | V28.1-017 |

No P0 gap is closed by wording alone. Each package below has an observable gate.

## 22. Required audit artefacts (exact contents)

| File | Must contain |
|---|---|
| `docs/v28/HARDWARE_PROFILE.json` | CPU/GPU enumeration from live probe, driver versions, RAM/UMA numbers with source, Tesla P40 presence true/false with command, timestamp-query capability, `last_reviewed`, `commit`. |
| `docs/v28/UI_UX_AUDIT.md` | Severity-ranked issues vs WCAG 2.2 SCs (focus, target size, contrast both themes, 200 % zoom, screen reader), compact/medium/expanded screenshots, theme drift status, `last_reviewed`. |
| `docs/v28/VISUAL_QA.md` | Byte sizes + SHA-256 prefixes for every current shot, scope labels (browser/AVD), ARIA snapshot state and whether `--check` exists, volatile-value masking status. |
| `docs/v28/CUDA_COMPATIBILITY.md` | Pin table (CUDA 12.9/sm_61, torch 2.7.1+cu126, driver R580), PTX allowlist, unsupported list (CUBIN/SASS/atomics/inline PTX), HIPIFY/ZLUDA/SCALE decisions, `cudaLaunchKernel` blocker R-03. |
| `docs/v28/BENCHMARKS.md` | Raw JSON paths, pp/tg or kernel name, repetitions, stddev, quant/build/flags, hardware, explicit non-claims (no server TTFT, no hosted score). |
| `docs/v28/RELEASE_CHECKLIST.md` | Version surfaces, gates, asset hashes, SHA256SUMS, tag/commit, cloud alias/HTTP, rollback to previous stable, owner-only items, AI-agent tool allowlist. |

Every artefact must end with `last_reviewed`, `commit` and `next_single_action`. Placeholder-only files are `FAIL`, not `PASS`.

## 23. New hard gates G20–G30

| Gate | Requirement | Evidence |
|---|---|---|
| G20 | Authority reconciled: R-01/R-03/R-04/R-05/R-10 fixed | grep for stale claims + `git diff --check` |
| G21 | Model-artifact truth: R-02 corrected across dlm docs; no download | filesystem glob + docs |
| G22 | Six audit artefacts exist with real contents and `last_reviewed` | files + sizes + hash index |
| G23 | Local build/CTest/Rust/repo gates green on final tree | exit codes |
| G24 | Visual/a11y truthful: both themes, compact/medium/expanded, ARIA check or explicit gap | screenshots + manifest |
| G25 | CUDA compatibility matrix honest: sm_61 text only, R-03 blocker visible, no CUBIN/ZLUDA/HIPIFY integration | docs + code grep |
| G26 | Benchmarks state protocol and non-comparability | raw JSON + BENCHMARKS.md |
| G27 | Release checklist tied to an exact commit with asset hashes and rollback | release API + download hash |
| G28 | Cloud alias from release commit + HTTP 200 + no private-data-upload claim | get_alias + fetch |
| G29 | Open questions A1/A2/A3/B-006/B-007/R-03/Q-NEW-01/S-02 visible | sampling docs |
| G30 | Session goal completed with report or precise blocker | goal_report |

## 24. Execution packages V28.1

| ID | Work item | Gate |
|---|---|---|
| V28.1-001 | Fix authority order in `AGENTS.md`, update branch/patch pointer, fix `ffi_smoke.rs` version assertion, add `hcsuda-rt` to CI Rust job | G20 + CTest |
| V28.1-002 | Correct DLM model-artifact ledger (R-02), vocab truth (R-07), stale branch (R-05); no download | G21 |
| V28.1-003 | `HARDWARE_PROFILE.json` from live probe | G22 |
| V28.1-004 | `UI_UX_AUDIT.md` with WCAG 2.2 severity list | G24 |
| V28.1-005 | `VISUAL_QA.md` V28 refresh with truthful scope | G24 |
| V28.1-006 | `CUDA_COMPATIBILITY.md` with web findings | G25 |
| V28.1-007 | `BENCHMARKS.md` with protocol/non-claims | G26 |
| V28.1-008 | `RELEASE_CHECKLIST.md` with release/rollback/tool allowlist | G27 |
| V28.1-009 | HCSIR/cuda-source unsupported catalogue fail-closed tests | G23 |
| V28.1-010 | Two-plane `proposer_diff()` wired into agent-bench v2 run path | G23 |
| V28.1-011 | Full gate sweep on final tree | G23 |
| V28.1-012 | Commit/push if and only if all gates G20–G29 pass | G27/G28 |
| V28.1-013 | Report blocker for owner-only items | G29/G30 |

## 25. GOAL — final objective of this plan

> **GOAL (V28.1):** Bring `AGENTS_HCSUDA_V28.md` to its honest final handoff state on this repository: reconcile the authority chain and stale version assertion, correct the model-artifact truth, create the six required audit artefacts from live evidence, verify visual/a11y/CUDA/benchmark/release claims, make all G20–G29 hard gates green or record them as precise blockers, then commit and push the result and report the final state with explicit owner-only gaps (A1/A2/A3, B-006/B-007, R-03, Q-NEW-01, social-preview upload). No model download, no 9B/Vulkan full-model run, no fake CUBIN/ZLUDA/HIPIFY integration, no self-declared stability beyond the published v16.0.2 evidence.

This GOAL block is the terminal section of the plan. When the file exists with this section, the controller sets it as the active session goal and works it autonomously, one bounded package at a time, until G30 is reported.
## 26. Final handoff record

V28.1 was executed after this file was written. The honest result is in [`docs/v28/V28_1_FINAL.md`](docs/v28/V28_1_FINAL.md): G20–G29 green, owner-only and research blockers retained, published release remains v16.0.2. The GOAL in §25 is reported complete with those blockers, not silently widened.

*Made with love by HCSMedia & timfromhcs.*
