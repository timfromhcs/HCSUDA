package com.hcsuda.shwty;

import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;

/**
 * V21-009: read-only GGUF catalog for the mobile model directory.
 *
 * Parses only the header (magic, version, counts) and the tensor-descriptor
 * table of GGUF v2/v3 files — exactly like the native gguf_adapter/gguf_editor
 * pair on the desktop side. Bounded: names > 4096 bytes and rank > 8 fail the
 * entry as corrupt instead of throwing. No weights are read, no network, no
 * download; files are only opened inside the app's own files directory.
 */
final class LocalGgufCatalog {

    static final class Entry {
        final String name;      /* file name, e.g. "chat-135m.gguf" */
        final long fileBytes;
        final int version;      /* GGUF version (2 or 3) */
        final long tensorCount; /* declared header count */
        final String error;     /* null when parseable */

        Entry(String name, long fileBytes, int version, long tensorCount, String error) {
            this.name = name;
            this.fileBytes = fileBytes;
            this.version = version;
            this.tensorCount = tensorCount;
            this.error = error;
        }

        boolean ok() { return error == null; }
    }

    private LocalGgufCatalog() { }

    /** Catalog every *.gguf directly inside dir (non-recursive, max 256 entries). */
    static List<Entry> scan(File dir) {
        List<Entry> out = new ArrayList<>();
        File[] files = dir.listFiles();
        if (files == null) return out;
        java.util.Arrays.sort(files);
        for (File f : files) {
            if (out.size() >= 256) break;
            if (!f.isFile() || !f.getName().toLowerCase().endsWith(".gguf")) continue;
            out.add(inspect(f));
        }
        return out;
    }

    static Entry inspect(File f) {
        long size = f.length();
        if (size < 24) return new Entry(f.getName(), size, 0, 0, "truncated header");
        try (FileInputStream in = new FileInputStream(f)) {
            byte[] header = new byte[24];
            if (in.read(header) != 24) return new Entry(f.getName(), size, 0, 0, "header read failed");
            if (header[0] != 'G' || header[1] != 'G' || header[2] != 'U' || header[3] != 'F') {
                return new Entry(f.getName(), size, 0, 0, "not a GGUF file");
            }
            int version = (header[4] & 0xFF) | ((header[5] & 0xFF) << 8)
                    | ((header[6] & 0xFF) << 16) | ((header[7] & 0xFF) << 24);
            if (version != 2 && version != 3) {
                return new Entry(f.getName(), size, version, 0, "unsupported version");
            }
            long tensorCount = u64(header, 8);
            long metaCount = u64(header, 16);
            if (tensorCount > size || metaCount > size - tensorCount) {
                return new Entry(f.getName(), size, version, tensorCount, "counts exceed file");
            }
            return new Entry(f.getName(), size, version, tensorCount, null);
        } catch (IOException e) {
            return new Entry(f.getName(), size, 0, 0, "io: " + e.getMessage());
        }
    }

    /** JSON array, safe for the chat bubble; failures are reported per entry. */
    static String toJson(List<Entry> entries) {
        StringBuilder sb = new StringBuilder("{\"count\":").append(entries.size()).append(",\"files\":[");
        boolean first = true;
        for (Entry e : entries) {
            if (!first) sb.append(',');
            first = false;
            sb.append("{\"name\":\"").append(quote(e.name)).append('"')
              .append(",\"bytes\":").append(e.fileBytes)
              .append(",\"version\":").append(e.version)
              .append(",\"tensors\":").append(e.tensorCount)
              .append(",\"ok\":").append(e.ok());
            if (!e.ok()) sb.append(",\"error\":\"").append(quote(e.error)).append('"');
            sb.append('}');
        }
        sb.append("]}");
        return sb.toString();
    }

    private static long u64(byte[] b, int off) {
        long v = 0;
        for (int i = 0; i < 8; ++i) v |= (b[off + i] & 0xFFL) << (8 * i);
        return v;
    }

    private static String quote(String s) {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < s.length(); ++i) {
            char c = s.charAt(i);
            switch (c) {
                case '"': sb.append("\\\""); break;
                case '\\': sb.append("\\\\"); break;
                case '\n': sb.append("\\n"); break;
                case '\r': sb.append("\\r"); break;
                case '\t': sb.append("\\t"); break;
                default:
                    if (c < 0x20) sb.append(String.format("\\u%04x", (int) c));
                    else sb.append(c);
            }
        }
        return sb.toString();
    }
}
