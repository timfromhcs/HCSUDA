# V31 Release — prepared, not published

Published truth remains v16.0.2 @ `73774cb`. Development identity v18.0.0-dev only. No tag, push, GitHub release or cloud deployment was performed in the autonomous V31 goal.

## Owner-only actions still required

1. **Consent for Qwen weights** — `docs/v31/CONSENT.md` has no OWNER_APPROVED row; V31-003/007 stay blocked. Required: repo, file, size, licence, revision, digest, memory cap.
2. **Release confirmation** — push/tag/GitHub release/cloud publish need explicit owner action. The owner's earlier push confirmation was for the V29 lane, not V31.
3. **Release signing keystore** — APK is debug-signed; release signing needs owner-provided keystore configuration.
4. **Physical arm64 QA** — all mobile evidence is from the x86_64 AVD; no physical phone result is claimed.
5. **B-007** — no 9B/Vulkan full-model run; the 9B GGUF is metadata-only in the app.
6. **Termux A/B licence decision** — inherited from V29; Option C shell is complete, official/standalone Termux remains owner-gated.
7. **Transport refactor decision** — V31-008/009 need a socket-callback REST API before true SSE and a server-side tool-authorization gate can be honest.

No stable claim. No fake approval, no fake streaming, no crypto-break or settled-proof claim.
