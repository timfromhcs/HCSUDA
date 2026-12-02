"""HCSUDA ONNX Runtime 4x image upscaler (Real-ESRGAN NCHW float32 [0..1]).

Uses only Python stdlib (struct, zlib) + numpy + onnxruntime so it runs directly
inside the repo .venv without requiring Pillow. Supports 24-bit BMP and 8-bit
non-interlaced PNG (grayscale, RGB, RGBA).
"""
import argparse
import os
import struct
import sys
import zlib

import numpy as np
import onnxruntime as ort

PNG_SIG = b"\x89PNG\r\n\x1a\n"
MAX_INPUT_DIM = 2048


def _paeth(a: int, b: int, c: int) -> int:
    p = a + b - c
    pa = abs(p - a)
    pb = abs(p - b)
    pc = abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    if pb <= pc:
        return b
    return c


def _unfilter_png_rows(raw: bytes, w: int, h: int, bpp: int) -> bytes:
    stride = w * bpp
    expected = h * (1 + stride)
    if len(raw) < expected:
        raise ValueError(f"truncated PNG scanlines: got {len(raw)}, expected {expected}")
    out = bytearray(h * stride)
    prev = bytearray(stride)
    pos = 0
    for y in range(h):
        ftype = raw[pos]
        pos += 1
        row = bytearray(raw[pos : pos + stride])
        pos += stride
        if ftype == 0:
            pass
        elif ftype == 1:
            for i in range(bpp, stride):
                row[i] = (row[i] + row[i - bpp]) & 0xFF
        elif ftype == 2:
            for i in range(stride):
                row[i] = (row[i] + prev[i]) & 0xFF
        elif ftype == 3:
            for i in range(stride):
                left = row[i - bpp] if i >= bpp else 0
                row[i] = (row[i] + ((left + prev[i]) >> 1)) & 0xFF
        elif ftype == 4:
            for i in range(stride):
                left = row[i - bpp] if i >= bpp else 0
                up = prev[i]
                up_left = prev[i - bpp] if i >= bpp else 0
                row[i] = (row[i] + _paeth(left, up, up_left)) & 0xFF
        else:
            raise ValueError(f"unsupported PNG filter type {ftype}")
        out[y * stride : (y + 1) * stride] = row
        prev = row
    return bytes(out)


def read_png_rgb(data: bytes) -> np.ndarray:
    if not data.startswith(PNG_SIG):
        raise ValueError("invalid PNG signature")
    pos = 8
    w = h = bit_depth = color_type = interlace = 0
    idat = bytearray()
    while pos + 8 <= len(data):
        length, ctype = struct.unpack(">I4s", data[pos : pos + 8])
        pos += 8
        if pos + length + 4 > len(data):
            raise ValueError("truncated PNG chunk")
        chunk = data[pos : pos + length]
        pos += length + 4  # skip CRC
        if ctype == b"IHDR":
            w, h, bit_depth, color_type, comp, filt, interlace = struct.unpack(">IIBBBBB", chunk)
            if comp != 0 or filt != 0 or interlace != 0:
                raise ValueError("unsupported PNG compression/filter/interlace mode")
        elif ctype == b"IDAT":
            idat.extend(chunk)
        elif ctype == b"IEND":
            break
    if w <= 0 or h <= 0 or w > MAX_INPUT_DIM or h > MAX_INPUT_DIM:
        raise ValueError(f"image dimensions out of bounds (1..{MAX_INPUT_DIM}): {w}x{h}")
    if bit_depth != 8 or color_type not in (0, 2, 6):
        raise ValueError(f"unsupported PNG format bit_depth={bit_depth} color_type={color_type}")
    bpp = {0: 1, 2: 3, 6: 4}[color_type]
    raw = zlib.decompress(bytes(idat))
    pixels = _unfilter_png_rows(raw, w, h, bpp)
    arr = np.frombuffer(pixels, dtype=np.uint8).reshape(h, w, bpp)
    if color_type == 0:
        arr = np.repeat(arr, 3, axis=2)
    elif color_type == 6:
        arr = arr[:, :, :3].copy()
    return arr


def write_png_rgb(path: str, rgb: np.ndarray) -> None:
    h, w, c = rgb.shape
    if c != 3:
        raise ValueError("expected HxWx3 RGB array")
    rows = b"".join(b"\x00" + rgb[y].tobytes() for y in range(h))
    compressed = zlib.compress(rows, level=6)

    def chunk(ctype: bytes, payload: bytes) -> bytes:
        crc = zlib.crc32(ctype + payload) & 0xFFFFFFFF
        return struct.pack(">I", len(payload)) + ctype + payload + struct.pack(">I", crc)

    ihdr = struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)
    with open(path, "wb") as f:
        f.write(PNG_SIG)
        f.write(chunk(b"IHDR", ihdr))
        f.write(chunk(b"IDAT", compressed))
        f.write(chunk(b"IEND", b""))


def read_bmp_rgb(data: bytes) -> np.ndarray:
    if len(data) < 54 or data[:2] != b"BM":
        raise ValueError("invalid BMP header")
    offset = struct.unpack_from("<I", data, 10)[0]
    w, h_signed = struct.unpack_from("<ii", data, 18)
    planes, bpp, comp = struct.unpack_from("<HHI", data, 26)
    if planes != 1 or comp != 0 or bpp not in (24, 32):
        raise ValueError(f"unsupported BMP format bpp={bpp} comp={comp}")
    top_down = h_signed < 0
    h = abs(h_signed)
    if w <= 0 or h <= 0 or w > MAX_INPUT_DIM or h > MAX_INPUT_DIM:
        raise ValueError(f"BMP dimensions out of bounds: {w}x{h}")
    bytes_px = bpp // 8
    row_stride = (w * bytes_px + 3) & ~3
    if offset + row_stride * h > len(data):
        raise ValueError("truncated BMP pixel payload")
    out = np.empty((h, w, 3), dtype=np.uint8)
    for y in range(h):
        src_y = y if top_down else (h - 1 - y)
        row_start = offset + src_y * row_stride
        row = np.frombuffer(data[row_start : row_start + w * bytes_px], dtype=np.uint8).reshape(w, bytes_px)
        out[y, :, 0] = row[:, 2]
        out[y, :, 1] = row[:, 1]
        out[y, :, 2] = row[:, 0]
    return out


def write_bmp_rgb(path: str, rgb: np.ndarray) -> None:
    h, w, c = rgb.shape
    if c != 3:
        raise ValueError("expected HxWx3 RGB array")
    row_stride = (w * 3 + 3) & ~3
    pad = b"\x00" * (row_stride - w * 3)
    img_bytes = row_stride * h
    file_header = struct.pack("<2sIHHI", b"BM", 54 + img_bytes, 0, 0, 54)
    info_header = struct.pack("<IiiHHIIiiII", 40, w, h, 1, 24, 0, img_bytes, 0, 0, 0, 0)
    bgr = rgb[:, :, ::-1]
    with open(path, "wb") as f:
        f.write(file_header)
        f.write(info_header)
        for y in range(h - 1, -1, -1):
            f.write(bgr[y].tobytes())
            if pad:
                f.write(pad)


def load_image_rgb(path: str) -> np.ndarray:
    with open(path, "rb") as f:
        data = f.read()
    if data.startswith(PNG_SIG):
        return read_png_rgb(data)
    if data[:2] == b"BM":
        return read_bmp_rgb(data)
    raise ValueError(f"unsupported image format (only 8-bit PNG and 24/32-bit BMP supported): {path}")


def save_image_rgb(path: str, rgb: np.ndarray) -> None:
    ext = os.path.splitext(path)[1].lower()
    if ext == ".bmp":
        write_bmp_rgb(path, rgb)
    else:
        write_png_rgb(path, rgb)


def upscale_tiled(session: ort.InferenceSession, rgb: np.ndarray, tile: int, overlap: int) -> np.ndarray:
    in_name = session.get_inputs()[0].name
    h, w, _ = rgb.shape
    img = rgb.astype(np.float32) / 255.0

    # Probe exact model scale factor using a tiny 8x8 tile.
    probe = np.zeros((1, 3, 8, 8), dtype=np.float32)
    probe_out = session.run(None, {in_name: probe})[0]
    if probe_out.ndim != 4 or probe_out.shape[1] != 3 or probe_out.shape[2] <= 8 or probe_out.shape[3] <= 8:
        raise ValueError(f"unexpected upscaler output shape: {probe_out.shape}")
    scale_y = probe_out.shape[2] // 8
    scale_x = probe_out.shape[3] // 8
    if probe_out.shape[2] != 8 * scale_y or probe_out.shape[3] != 8 * scale_x:
        raise ValueError(f"non-integer upscaler scale from probe shape {probe_out.shape}")

    out = np.zeros((h * scale_y, w * scale_x, 3), dtype=np.uint8)
    for y0 in range(0, h, tile):
        y1 = min(y0 + tile, h)
        iy0 = max(0, y0 - overlap)
        iy1 = min(h, y1 + overlap)
        for x0 in range(0, w, tile):
            x1 = min(x0 + tile, w)
            ix0 = max(0, x0 - overlap)
            ix1 = min(w, x1 + overlap)

            patch = img[iy0:iy1, ix0:ix1, :]
            nchw = np.transpose(patch, (2, 0, 1))[np.newaxis, ...].astype(np.float32)
            pred = session.run(None, {in_name: nchw})[0][0]
            hwc = np.transpose(pred, (1, 2, 0))

            cy0 = (y0 - iy0) * scale_y
            cy1 = cy0 + (y1 - y0) * scale_y
            cx0 = (x0 - ix0) * scale_x
            cx1 = cx0 + (x1 - x0) * scale_x
            cropped = np.clip(np.rint(hwc[cy0:cy1, cx0:cx1, :] * 255.0), 0.0, 255.0).astype(np.uint8)
            out[y0 * scale_y : y1 * scale_y, x0 * scale_x : x1 * scale_x, :] = cropped
    return out


def main() -> int:
    parser = argparse.ArgumentParser(description="HCSUDA ONNX 4x super-resolution upscaler")
    parser.add_argument("--model", required=True, help="Path to *.onnx upscaler model")
    parser.add_argument("--input", required=True, help="Input PNG or BMP image")
    parser.add_argument("--output", required=True, help="Output PNG or BMP image")
    parser.add_argument("--tile", type=int, default=128, help="Tile size in pixels (16..512)")
    parser.add_argument("--overlap", type=int, default=16, help="Tile overlap padding in pixels (0..64)")
    args = parser.parse_args()

    if not os.path.isfile(args.model):
        print(f"error: upscaler model not found: {args.model}", file=sys.stderr)
        return 1
    if not os.path.isfile(args.input):
        print(f"error: input image not found: {args.input}", file=sys.stderr)
        return 1
    if args.tile < 16 or args.tile > 512 or args.overlap < 0 or args.overlap > 64:
        print("error: tile must be 16..512 and overlap 0..64", file=sys.stderr)
        return 2

    rgb = load_image_rgb(args.input)
    in_h, in_w, _ = rgb.shape
    providers = [p for p in ("DmlExecutionProvider", "CPUExecutionProvider") if p in ort.get_available_providers()]
    if not providers:
        providers = ["CPUExecutionProvider"]
    session = ort.InferenceSession(args.model, providers=providers)
    out_rgb = upscale_tiled(session, rgb, tile=args.tile, overlap=args.overlap)
    out_dir = os.path.dirname(os.path.abspath(args.output))
    if out_dir:
        os.makedirs(out_dir, exist_ok=True)
    save_image_rgb(args.output, out_rgb)
    out_h, out_w, _ = out_rgb.shape
    print(f"UPSCALE_ONNX_OK: {args.output} {in_w}x{in_h} -> {out_w}x{out_h} ({os.path.getsize(args.output)} bytes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
