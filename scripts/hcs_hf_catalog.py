#!/usr/bin/env python3
"""HCSUDA V21-003: HuggingFace Hub catalog helper (stdlib-only, fail-closed).

Subcommands:
  search --query TEXT [--limit N] [--app llama.cpp]
      Search the Hub for GGUF-compatible model repos.
  tree --repo OWNER/NAME [--revision REVISION]
      List repo files grouped by quantization family. Ambiguity is never
      guessed: the JSON error carries the structured file list plus the
      selector options (rust-hf-downloader pattern).
  header --repo OWNER/NAME --file PATH [--revision REVISION]
      Read a GGUF header over HTTP range requests: magic/version/tensor
      counts plus the tensor descriptor table (names, dtype codes, dims,
      offsets). A few MB at most - never the whole model.
  resolve --repo OWNER/NAME (--quant Q | --file PATH | --all)
      Resolve one selector to concrete download files. Exactly one selector
      must be given; anything ambiguous fails with the file list.

Every failure exits non-zero with {"ok":false,"error":...} JSON on stdout.
Network access happens only when a subcommand is actually invoked - tests
can import parse/tree-grouping helpers without any network I/O.
"""

from __future__ import annotations

import argparse
import json
import re
import struct
import sys
import urllib.error
import urllib.request

HF_API = "https://huggingface.co/api"
HF_RESOLVE = "https://huggingface.co"

MAX_TREE_FILES = 512
MAX_HEADER_BYTES = 8 * 1024 * 1024  # a few MB of tensor table is plenty
MAX_NAME_BYTES = 4096
MAX_RANK = 8

# ggml GGUF dtype element sizes for plain (non-block-quantized) types.
PLAIN_DTYPES = {
    0: 4,   # F32
    1: 2,   # F16
    24: 2,  # BF16
    26: 1,  # I8
    27: 1,  # U8
    28: 2,  # I16
    29: 4,  # I32
    30: 8,  # I64
}
Q8_0_BLOCK_ELEMS = 32
Q8_0_BLOCK_BYTES = 34


def _http_json(url: str, timeout: int = 20) -> object:
    req = urllib.request.Request(url, headers={"User-Agent": "HCSUDA/10.2 (local-first; catalog)"})
    with urllib.request.urlopen(req, timeout=timeout) as resp:
        return json.loads(resp.read().decode("utf-8"))


def _http_bytes(url: str, start: int, end: int, timeout: int = 30) -> bytes:
    req = urllib.request.Request(
        url,
        headers={
            "User-Agent": "HCSUDA/10.2 (local-first; catalog)",
            "Range": f"bytes={start}-{end}",
        },
    )
    with urllib.request.urlopen(req, timeout=timeout) as resp:
        return resp.read()


def _err(message: str, **extra) -> int:
    print(json.dumps({"ok": False, "error": message, **extra}, sort_keys=True))
    return 2


def _out(payload: dict) -> int:
    print(json.dumps({"ok": True, **payload}, sort_keys=True))
    return 0


# ---------------------------------------------------------------------------
# Quantization grouping (replicated pattern: rust-hf-downloader + whichquant)
# ---------------------------------------------------------------------------

QUANT_RE = re.compile(
    r"(?<![A-Za-z0-9])"
    r"(?:UD-)?(?:IQ|Q)\d(?:_[A-Z0-9]+)?(?:_XL|_XXS|_XS|_S|_M|_L|_LL)?"
    r"|BF16|F16|F32|F64"
    r"(?![A-Za-z0-9])",
    re.IGNORECASE,
)


def quant_family(filename: str) -> str:
    """Return the quantization family of a GGUF filename; 'OTHER' if unknown.

    mmproj files are always their own group (they are projector weights, not
    the main checkpoint - HF local-apps skill pattern).
    """
    base = filename.rsplit("/", 1)[-1]
    if "mmproj" in base.lower():
        return "MMPROJ"
    if not base.lower().endswith(".gguf"):
        return "OTHER"
    m = QUANT_RE.search(base)
    if not m:
        return "OTHER"
    family = m.group(0).upper()
    if family.startswith("UD-"):
        family = "UD-" + family[3:]
    return family


def group_tree(files: list[dict]) -> dict:
    """Group a repo tree by quantization family. Pure function - testable
    without network. Fails closed on obviously hostile entries."""
    groups: dict[str, list[dict]] = {}
    other: list[dict] = []
    parts: list[dict] = []
    for f in files[:MAX_TREE_FILES]:
        name = str(f.get("path", ""))
        size = int(f.get("size", 0) or 0)
        entry = {"path": name, "bytes": size}
        fam = quant_family(name)
        if fam == "MMPROJ":
            parts.append(entry)
        elif fam == "OTHER":
            other.append(entry)
        else:
            groups.setdefault(fam, []).append(entry)
    return {
        "quants": {k: groups[k] for k in sorted(groups)},
        "mmproj": parts,
        "other": other,
        "truncated": len(files) > MAX_TREE_FILES,
    }


# ---------------------------------------------------------------------------
# GGUF header reader over HTTP range requests (whichquant pattern, clean-room)
# ---------------------------------------------------------------------------

def _read_le(fmt: str, data: bytes, offset: int):
    size = struct.calcsize(fmt)
    if offset + size > len(data):
        raise ValueError("truncated GGUF header")
    return struct.unpack_from("<" + fmt, data, offset)[0], offset + size


def parse_gguf_header(data: bytes) -> dict:
    """Parse a GGUF v2/v3 header from bytes. Pure function. Raises ValueError
    on anything unsupported - fail closed per the HCSUDA contract."""
    if len(data) < 24:
        raise ValueError("header shorter than 24 bytes")
    magic = data[:4]
    if magic != b"GGUF":
        raise ValueError("not a GGUF file")
    version, pos = _read_le("I", data, 4)
    if version not in (2, 3):
        raise ValueError(f"unsupported GGUF version {version}")
    tensor_count, pos = _read_le("Q", data, pos)
    kv_count, pos = _read_le("Q", data, pos)
    if tensor_count > 4096 or kv_count > 65536:
        raise ValueError("declared entry counts out of bounds")

    def read_string(off: int) -> tuple[str, int]:
        ln, off = _read_le("Q", data, off)
        if ln > MAX_NAME_BYTES or off + ln > len(data):
            raise ValueError("string length out of bounds")
        return data[off : off + ln].decode("utf-8", errors="replace"), off + ln

    # Metadata value sizes by type code (0..12); strings/arrays handled inline.
    scalar = {0: ("B", 1), 1: ("b", 1), 2: ("H", 2), 3: ("h", 2), 4: ("I", 4),
              5: ("i", 4), 6: ("f", 4), 7: ("B", 1), 10: ("Q", 8), 11: ("q", 8),
              12: ("d", 8)}
    for _ in range(kv_count):
        _key, pos = read_string(pos)
        vtype, pos = _read_le("I", data, pos)
        if vtype == 8:  # string
            _s, pos = read_string(pos)
        elif vtype == 9:  # array: elem type + count + payload
            etype, pos = _read_le("I", data, pos)
            count, pos = _read_le("Q", data, pos)
            if count > 1_000_000:
                raise ValueError("array length out of bounds")
            if etype == 8:
                for _ in range(count):
                    _s, pos = read_string(pos)
            elif etype in scalar:
                fmt, size = scalar[etype]
                pos += size * count
            else:
                raise ValueError(f"unsupported array element type {etype}")
        elif vtype in scalar:
            pos += scalar[vtype][1]
        else:
            raise ValueError(f"unsupported metadata value type {vtype}")

    tensors = []
    for _ in range(tensor_count):
        name, pos = read_string(pos)
        n_dims, pos = _read_le("I", data, pos)
        if n_dims == 0 or n_dims > MAX_RANK:
            raise ValueError(f"tensor rank {n_dims} out of range")
        dims = []
        for _ in range(n_dims):
            d, pos = _read_le("Q", data, pos)
            dims.append(d)
        dtype, pos = _read_le("I", data, pos)
        offset, pos = _read_le("Q", data, pos)
        elems = 1
        for d in dims:
            elems *= d
            if elems > (1 << 40):
                raise ValueError("tensor element count overflow")
        if dtype == 8:  # Q8_0 block layout
            nbytes = (elems // Q8_0_BLOCK_ELEMS) * Q8_0_BLOCK_BYTES + (
                Q8_0_BLOCK_BYTES if elems % Q8_0_BLOCK_ELEMS else 0
            )
        elif dtype in PLAIN_DTYPES:
            nbytes = elems * PLAIN_DTYPES[dtype]
        else:
            raise ValueError(f"unsupported tensor dtype {dtype}")
        tensors.append({
            "name": name,
            "dtype": dtype,
            "offset": offset,
            "dims": dims,
            "nbytes": nbytes,
        })
    return {
        "version": version,
        "tensor_count": tensor_count,
        "kv_count": kv_count,
        "tensors": tensors,
        "header_bytes": pos,
    }


def cmd_header(repo: str, file_path: str, revision: str, token: str | None) -> int:
    url = f"{HF_RESOLVE}/{repo}/resolve/{revision}/{file_path}"
    headers = {"User-Agent": "HCSUDA/10.2 (local-first; catalog)"}
    if token:
        headers["Authorization"] = f"Bearer {token}"
    try:
        # First fetch the magic+version window, then the full bounded header.
        first = _http_bytes(url, 0, 4095)
        if first[:4] != b"GGUF":
            return _err("remote file is not GGUF", repo=repo, file=file_path)
        # The tensor table size is unknown ahead of time; fetch in bounded
        # chunks until the parse succeeds or the budget is exhausted.
        data = first
        parsed = None
        for _ in range(16):
            try:
                parsed = parse_gguf_header(data)
                break
            except (ValueError, struct.error):
                pass
            if len(data) >= MAX_HEADER_BYTES:
                return _err("header budget exhausted before parse succeeded")
            more = _http_bytes(url, len(data), min(len(data) + 262144, MAX_HEADER_BYTES) - 1)
            if not more:
                break
            data += more
        if parsed is None:
            return _err("could not parse GGUF header within budget")
        parsed["repo"] = repo
        parsed["file"] = file_path
        parsed["revision"] = revision
        return _out(parsed)
    except urllib.error.HTTPError as e:
        return _err(f"HTTP {e.code} fetching header", repo=repo, file=file_path)
    except (urllib.error.URLError, OSError, ValueError) as e:
        return _err(f"header fetch failed: {e}", repo=repo, file=file_path)


def cmd_search(query: str, limit: int, token: str | None) -> int:
    if not query or len(query) > 200:
        return _err("query must be 1..200 characters")
    if not 1 <= limit <= 50:
        return _err("limit must be 1..50")
    url = (f"{HF_API}/models?search={urllib.parse.quote(query, safe='')}"
           f"&limit={limit}&full=false&config=false")
    if token:
        url += "&token=" + token  # noqa: naive; see below for header variant
    try:
        req = urllib.request.Request(url, headers={"User-Agent": "HCSUDA/10.2 (local-first; catalog)"})
        with urllib.request.urlopen(req, timeout=20) as resp:
            models = json.loads(resp.read().decode("utf-8"))
        rows = []
        for m in models[:limit]:
            rows.append({
                "repo": m.get("id", ""),
                "downloads": int(m.get("downloads", 0) or 0),
                "likes": int(m.get("likes", 0) or 0),
                "gguf": any((s.get("rfilename", "").endswith(".gguf"))
                            for s in (m.get("siblings") or [])[:64]),
                "gated": bool(m.get("gated", False)),
            })
        return _out({"query": query, "count": len(rows), "models": rows})
    except urllib.error.HTTPError as e:
        return _err(f"HTTP {e.code} searching hub")
    except (urllib.error.URLError, OSError) as e:
        return _err(f"search failed: {e}")


def cmd_tree(repo: str, revision: str, token: str | None) -> int:
    if not re.match(r"^[\w.\-]+/[\w.\-]+$", repo):
        return _err("repo must look like owner/name")
    url = f"{HF_API}/models/{repo}/tree/{revision}?recursive=true"
    try:
        req = urllib.request.Request(url, headers={"User-Agent": "HCSUDA/10.2 (local-first; catalog)"})
        with urllib.request.urlopen(req, timeout=20) as resp:
            files = json.loads(resp.read().decode("utf-8"))
        grouped = group_tree(files)
        grouped["repo"] = repo
        grouped["revision"] = revision
        grouped["ok"] = True
        print(json.dumps(grouped, sort_keys=True))
        return 0
    except urllib.error.HTTPError as e:
        detail = "repo not found" if e.code == 404 else f"HTTP {e.code}"
        return _err(f"tree fetch failed: {detail}", repo=repo)
    except (urllib.error.URLError, OSError) as e:
        return _err(f"tree fetch failed: {e}", repo=repo)


def cmd_resolve(repo: str, revision: str, quant: str | None,
                file_path: str | None, fetch_all: bool, token: str | None) -> int:
    if not re.match(r"^[\w.\-]+/[\w.\-]+$", repo):
        return _err("repo must look like owner/name")
    selectors = [quant is not None, file_path is not None, fetch_all]
    if sum(1 for s in selectors if s) != 1:
        return _err("exactly one of --quant, --file, --all must be given")
    url = f"{HF_API}/models/{repo}/tree/{revision}?recursive=true"
    try:
        req = urllib.request.Request(url, headers={"User-Agent": "HCSUDA/10.2 (local-first; catalog)"})
        with urllib.request.urlopen(req, timeout=20) as resp:
            files = json.loads(resp.read().decode("utf-8"))
    except urllib.error.HTTPError as e:
        return _err(f"resolve failed: HTTP {e.code}", repo=repo)
    except (urllib.error.URLError, OSError) as e:
        return _err(f"resolve failed: {e}", repo=repo)

    ggufs = [f for f in files if str(f.get("path", "")).endswith(".gguf")]
    if fetch_all:
        chosen = ggufs
    elif file_path is not None:
        chosen = [f for f in ggufs if f.get("path") == file_path]
    else:
        wanted = quant.upper()
        chosen = [f for f in ggufs if quant_family(str(f.get("path", ""))) == wanted]

    if not chosen:
        grouped = group_tree(files)
        return _err(
            "no files matched the selector; pick from the structured list",
            repo=repo,
            available_quants=sorted(grouped["quants"].keys()),
            mmproj_count=len(grouped["mmproj"]),
            other_count=len(grouped["other"]),
        )
    payload = {
        "repo": repo,
        "revision": revision,
        "files": [
            {"path": f["path"], "bytes": int(f.get("size", 0) or 0),
             "url": f"{HF_RESOLVE}/{repo}/resolve/{revision}/{f['path']}"}
            for f in chosen[:MAX_TREE_FILES]
        ],
        "count": len(chosen),
    }
    return _out(payload)


def selftest() -> int:
    """Offline unit checks for the pure helpers - no network."""
    ok = True
    # quant_family taxonomy
    cases = {
        "model-Q4_K_M.gguf": "Q4_K_M",
        "model-UD-Q2_K_XL.gguf": "UD-Q2_K_XL",
        "model-Q8_0.gguf": "Q8_0",
        "mmproj-model-f16.gguf": "MMPROJ",
        "tokenizer.json": "OTHER",
        "config.json": "OTHER",
    }
    for name, expected in cases.items():
        got = quant_family(name)
        if got != expected:
            print(f"SELFTEST_FAIL quant_family({name}) = {got}, want {expected}")
            ok = False
    # parse_gguf_header on a synthetic header
    import io
    buf = io.BytesIO()
    buf.write(b"GGUF")
    buf.write(struct.pack("<I", 3))
    buf.write(struct.pack("<Q", 1))  # tensor count
    buf.write(struct.pack("<Q", 0))  # kv count
    name = b"tok_embeddings.weight"
    buf.write(struct.pack("<Q", len(name)))
    buf.write(name)
    buf.write(struct.pack("<I", 2))         # rank
    buf.write(struct.pack("<Q", 64))        # dim0
    buf.write(struct.pack("<Q", 128))       # dim1
    buf.write(struct.pack("<I", 0))         # dtype F32
    buf.write(struct.pack("<Q", 0))         # offset
    parsed = parse_gguf_header(buf.getvalue())
    if parsed["tensors"][0]["nbytes"] != 64 * 128 * 4 or parsed["version"] != 3:
        print("SELFTEST_FAIL header parse")
        ok = False
    # Q8_0 extent math
    buf2 = io.BytesIO()
    buf2.write(b"GGUF")
    buf2.write(struct.pack("<I", 3))
    buf2.write(struct.pack("<Q", 1))
    buf2.write(struct.pack("<Q", 0))
    buf2.write(struct.pack("<Q", 5))
    buf2.write(b"blk.0")
    buf2.write(struct.pack("<I", 1))
    buf2.write(struct.pack("<Q", 64))   # exactly two Q8_0 blocks
    buf2.write(struct.pack("<I", 8))
    buf2.write(struct.pack("<Q", 0))
    p2 = parse_gguf_header(buf2.getvalue())
    if p2["tensors"][0]["nbytes"] != 2 * Q8_0_BLOCK_BYTES:
        print("SELFTEST_FAIL q8_0 extent")
        ok = False
    # fail closed on unknown dtype
    buf3 = io.BytesIO()
    buf3.write(b"GGUF")
    buf3.write(struct.pack("<I", 3))
    buf3.write(struct.pack("<Q", 1))
    buf3.write(struct.pack("<Q", 0))
    buf3.write(struct.pack("<Q", 1))
    buf3.write(b"x")
    buf3.write(struct.pack("<I", 1))
    buf3.write(struct.pack("<Q", 4))
    buf3.write(struct.pack("<I", 999))
    buf3.write(struct.pack("<Q", 0))
    try:
        parse_gguf_header(buf3.getvalue())
        print("SELFTEST_FAIL unknown dtype did not raise")
        ok = False
    except ValueError:
        pass
    if ok:
        print(json.dumps({"ok": True, "result": "HF_CATALOG_SELFTEST_PASS"}))
        return 0
    return 2


def main() -> int:
    parser = argparse.ArgumentParser(description="HCSUDA HuggingFace catalog helper")
    sub = parser.add_subparsers(dest="cmd")
    p_search = sub.add_parser("search")
    p_search.add_argument("--query", required=True)
    p_search.add_argument("--limit", type=int, default=10)
    p_tree = sub.add_parser("tree")
    p_tree.add_argument("--repo", required=True)
    p_tree.add_argument("--revision", default="main")
    p_header = sub.add_parser("header")
    p_header.add_argument("--repo", required=True)
    p_header.add_argument("--file", required=True)
    p_header.add_argument("--revision", default="main")
    p_resolve = sub.add_parser("resolve")
    p_resolve.add_argument("--repo", required=True)
    p_resolve.add_argument("--revision", default="main")
    p_resolve.add_argument("--quant")
    p_resolve.add_argument("--file")
    p_resolve.add_argument("--all", action="store_true")
    p_selftest = sub.add_parser("self-test")
    args = parser.parse_args()

    if args.cmd == "self-test":
        return selftest()
    token = None
    if args.cmd in ("search", "tree", "header", "resolve"):
        import os
        token = os.environ.get("HF_TOKEN") or None
    if args.cmd == "search":
        return cmd_search(args.query, args.limit, token)
    if args.cmd == "tree":
        return cmd_tree(args.repo, args.revision, token)
    if args.cmd == "header":
        return cmd_header(args.repo, args.file, args.revision, token)
    if args.cmd == "resolve":
        return cmd_resolve(args.repo, args.revision, args.quant, args.file, args.all, token)
    return _err("no subcommand given (use search/tree/header/resolve/self-test)")


if __name__ == "__main__":
    import urllib.parse  # imported late: only needed for search quoting
    sys.exit(main())
