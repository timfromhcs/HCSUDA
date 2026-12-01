# ADR 0005 — Dual-era MCP compatibility

Status: proposed, 2026-12-01.

## Context

HCSBridge MCP implements a local, newline-delimited stdio server with
`2025-11-25` initialization and seven read-only tools. The final
`2026-07-28` revision requires version and client capabilities in
`params._meta` on each request and permits optional client identity. It uses `server/discover` for discovery, with
distinct result and error formats. Changing the version returned by the
existing `initialize` handler would break the legacy lifecycle.

## Decision

- Keep the legacy stdio handshake and response format. Add modern stdio
  handling for properly identified requests on the same entry point.
- Parse the JSON envelope, params, metadata and tool arguments as distinct
  objects before dispatch. Include bounded UTF-8 input, depth, and malformed
  message fixtures. Preserve opaque request IDs.
- Share tool implementations across revisions. Modern responses follow the
  revision's discovery, request metadata, result and error schemas. Preserve
  the read-only tool inventory and local model-catalog restrictions.
- Qualify modern stdio first through native process and protocol tests. Keep HTTP
  a separate opt-in binding with loopback defaults and per-request authorization.
  Require Origin and routing-header validation and body limits before enabling it.
- The HTTP experiment uses `POST /mcp` on the existing loopback listener when
  `--experimental-mcp-http` is set. It reuses bearer authentication, Host/Origin
  policy and the REST body/rate limits. It uses JSON replies for discovery and
  the read-only tool inventory. It advertises `2026-07-28` over HTTP. Legacy
  handshakes remain available over stdio.
- Consider Tasks and Apps as explicit extensions after a job runner and
  cancellation behavior have separate evidence.

## Acceptance

Pass legacy lifecycle and tool regression tests, then run modern discovery,
unsupported version, required metadata, malformed envelope, and typed tool
success/error cases against the real stdio executable. Exercise both revisions
with an upstream client or conformance suite. Publish transport and revision
support once those fixtures pass.

## References

- [Versioning and compatibility](https://modelcontextprotocol.io/specification/2026-07-28/basic/versioning)
- [Stdio transport](https://modelcontextprotocol.io/specification/2026-07-28/basic/transports/stdio)
- [Streamable HTTP transport](https://modelcontextprotocol.io/specification/2026-07-28/basic/transports/streamable-http)
- [Tool schemas and result formats](https://modelcontextprotocol.io/specification/2026-07-28/server/tools)
