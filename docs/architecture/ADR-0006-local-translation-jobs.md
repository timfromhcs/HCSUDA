# ADR 0006 — Bounded local translation jobs

Status: accepted for the experimental REST subset, 2026-12-01.

The existing synchronous scanner remains the source of translation diagnostics. The
first asynchronous job runs that same scanner on a submitted source body. A single
worker runs bounded jobs and publishes the scanner's actual structured report.

- Enable the job routes with `hcsbridge-rest --experimental-jobs`. Use existing
  loopback, Host/Origin checks, bearer authentication, body limits and rate limits.
- Submit using `POST /api/v1/jobs/translation-scan`, poll using
  `GET /api/v1/jobs/{id}`, and request cancellation using `DELETE /api/v1/jobs/{id}`.
- Keep up to 16 jobs in memory and evict the oldest terminal entry when capacity
  is needed. Active jobs consume a slot until completion. A full active queue
  rejects requests with 429. IDs and reports expire on process exit.
- Cancel queued work immediately. A running scan finishes its bounded CPU pass
  and discards the result when cancellation has been requested. Completed jobs
  reject cancellation with 409.
- Keep submitted source in memory. Persisted jobs, model execution, GPU
  scheduling and MCP Tasks need separate retention, resource and access designs.
