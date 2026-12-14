package com.hcsuda.shwty;

import android.content.Context;

import org.json.JSONArray;
import org.json.JSONObject;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.net.URLEncoder;
import java.security.MessageDigest;
import java.util.ArrayList;
import java.util.List;

/**
 * V33-004: in-app Hugging Face model downloader for SHWTY Mobile.
 *
 * Contract mirrors the desktop downloader (scripts/hcs_hf_download.py):
 * streams to a .part file, verifies SHA-256 against the Hub LFS oid when
 * present, and only then atomically renames into files/hcsuda-model/.
 * A mismatch deletes the partial file and fails — never a silent accept.
 * No token is stored or sent; public repos only. Weights are downloaded
 * on explicit user confirmation in the UI and are never bundled in the APK.
 */
final class HfModelDownloader {

    interface Progress {
        void onProgress(long received, long total);
    }

    static final class Entry {
        final String repo;
        final String path;
        final long bytes;
        final String sha256; // LFS oid from the Hub tree API, may be null

        Entry(String repo, String path, long bytes, String sha256) {
            this.repo = repo;
            this.path = path;
            this.bytes = bytes;
            this.sha256 = sha256;
        }
    }

    // Curated, consented entry (docs/v32/CONSENT.md): Apache-2.0, pinned revision.
    static final String DQWEN_REPO = "UT-IFML/dQwen3.5-0.8B-Base";
    static final String DQWEN_REVISION = "a3005b4546bfa4840e9120b24c3f64171a8f3db4";
    static final Entry DQWEN_ENTRY = new Entry(DQWEN_REPO, "model.safetensors",
            1504822808L, "ef14cffbe345b48833abf43a83cc0cda9af4d3e17c4f868da8f67ce5a42450dc");

    private static String get(String url) throws Exception {
        HttpURLConnection c = (HttpURLConnection) new URL(url).openConnection();
        c.setConnectTimeout(20000);
        c.setReadTimeout(60000);
        c.setRequestProperty("User-Agent", "SHWTY-Mobile/17.0 (local-first)");
        int code = c.getResponseCode();
        InputStream in = code >= 400 ? c.getErrorStream() : c.getInputStream();
        StringBuilder sb = new StringBuilder();
        byte[] buf = new byte[8192];
        int n;
        while ((n = in.read(buf)) >= 0) {
            sb.append(new String(buf, 0, n, "UTF-8"));
        }
        in.close();
        c.disconnect();
        if (code >= 400) {
            throw new Exception("HTTP " + code + " from Hugging Face");
        }
        return sb.toString();
    }

    /** Search public HF models; returns repo ids ordered by downloads. */
    static List<String> search(String query) throws Exception {
        String u = "https://huggingface.co/api/models?search="
                + URLEncoder.encode(query, "UTF-8") + "&limit=10&sort=downloads&direction=-1";
        JSONArray arr = new JSONArray(get(u));
        List<String> out = new ArrayList<>();
        for (int i = 0; i < arr.length(); i++) {
            out.add(arr.getJSONObject(i).getString("id"));
        }
        return out;
    }

    /** List downloadable .gguf/.safetensors files of a repo at a revision. */
    static List<Entry> tree(String repo, String revision) throws Exception {
        String rev = (revision == null || revision.isEmpty()) ? "main" : revision;
        String u = "https://huggingface.co/api/models/" + repo + "/tree/" + rev + "?recursive=true";
        JSONArray arr = new JSONArray(get(u));
        List<Entry> out = new ArrayList<>();
        for (int i = 0; i < arr.length(); i++) {
            JSONObject o = arr.getJSONObject(i);
            String path = o.optString("path", "");
            String low = path.toLowerCase();
            if (!(low.endsWith(".gguf") || low.endsWith(".safetensors"))) {
                continue;
            }
            String oid = null;
            if (o.has("lfs") && !o.isNull("lfs")) {
                oid = o.getJSONObject("lfs").optString("oid", null);
            }
            out.add(new Entry(repo, path, o.optLong("size", -1), oid));
        }
        return out;
    }

    static File modelDir(Context ctx) {
        File dir = new File(ctx.getFilesDir(), "hcsuda-model");
        if (!dir.exists()) {
            dir.mkdirs();
        }
        return dir;
    }

    /**
     * Download one entry with .part staging + SHA-256 verification.
     * Returns the final file on verified success; throws on any failure.
     */
    static File download(Context ctx, Entry e, String revision, Progress progress) throws Exception {
        String rev = (revision == null || revision.isEmpty()) ? "main" : revision;
        String url = "https://huggingface.co/" + e.repo + "/resolve/" + rev + "/" + e.path;
        File dir = modelDir(ctx);
        String name = e.path.substring(e.path.lastIndexOf('/') + 1);
        if (name.isEmpty() || name.contains("..")) {
            throw new Exception("invalid file name");
        }
        File part = new File(dir, name + ".part");
        HttpURLConnection c = (HttpURLConnection) new URL(url).openConnection();
        c.setConnectTimeout(20000);
        c.setReadTimeout(120000);
        c.setRequestProperty("User-Agent", "SHWTY-Mobile/17.0 (local-first)");
        int code = c.getResponseCode();
        if (code >= 400) {
            throw new Exception("HTTP " + code + " downloading " + e.path);
        }
        long total = c.getContentLengthLong();
        InputStream in = c.getInputStream();
        OutputStream out = new FileOutputStream(part);
        byte[] buf = new byte[65536];
        long received = 0;
        int n;
        try {
            while ((n = in.read(buf)) >= 0) {
                out.write(buf, 0, n);
                received += n;
                if (progress != null) {
                    progress.onProgress(received, total > 0 ? total : e.bytes);
                }
            }
        } finally {
            out.close();
            in.close();
            c.disconnect();
        }
        if (e.sha256 != null && e.sha256.length() == 64) {
            String actual = sha256Hex(part);
            if (!actual.equalsIgnoreCase(e.sha256)) {
                part.delete();
                throw new Exception("SHA-256 mismatch (expected " + e.sha256 + ", got " + actual + ")");
            }
        }
        File dest = new File(dir, name);
        if (dest.exists()) {
            dest.delete();
        }
        if (!part.renameTo(dest)) {
            throw new Exception("could not finalize downloaded file");
        }
        return dest;
    }

    static String sha256Hex(File f) throws Exception {
        MessageDigest md = MessageDigest.getInstance("SHA-256");
        InputStream in = new FileInputStream(f);
        byte[] buf = new byte[65536];
        int n;
        try {
            while ((n = in.read(buf)) >= 0) {
                md.update(buf, 0, n);
            }
        } finally {
            in.close();
        }
        StringBuilder sb = new StringBuilder();
        for (byte b : md.digest()) {
            sb.append(String.format("%02x", b));
        }
        return sb.toString();
    }

    static String fmtBytes(long b) {
        if (b < 0) {
            return "unknown size";
        }
        if (b >= 1024 * 1024 * 1024) {
            return String.format("%.2f GB", b / 1073741824.0);
        }
        if (b >= 1024 * 1024) {
            return String.format("%.1f MB", b / 1048576.0);
        }
        return b + " B";
    }
}
