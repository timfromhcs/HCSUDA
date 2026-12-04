package com.hcsuda.shwty;

import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.Locale;

final class LocalTools {
    private static final String PREFS = "shwty_local";

    static String quote(String text) {
        String escaped = text.replace("\\", "\\\\").replace("\"", "\\\"")
                .replace("\n", "\\n").replace("\r", "\\r").replace("\t", "\\t");
        return "\"" + escaped + "\"";
    }

    static String calc(String expression) {
        try {
            Parser parser = new Parser(expression);
            double value = parser.parse();
            if (Double.isNaN(value) || Double.isInfinite(value)) throw new IllegalArgumentException("non-finite");
            return String.format(Locale.ROOT, "{\"ok\":true,\"result\":%.6f}", value);
        } catch (Exception e) {
            return "{\"ok\":false,\"error\":" + quote(String.valueOf(e.getMessage())) + "}";
        }
    }

    private static final class Parser {
        private final String text;
        private int pos;

        Parser(String text) {
            this.text = text;
        }

        double parse() {
            double value = sum();
            skip();
            if (pos != text.length()) throw new IllegalArgumentException("unexpected input");
            return value;
        }

        private void skip() {
            while (pos < text.length() && Character.isWhitespace(text.charAt(pos))) pos++;
        }

        private double sum() {
            double value = product();
            while (true) {
                skip();
                if (pos >= text.length()) return value;
                char op = text.charAt(pos);
                if (op != '+' && op != '-') return value;
                pos++;
                double right = product();
                value = op == '+' ? value + right : value - right;
            }
        }

        private double product() {
            double value = power();
            while (true) {
                skip();
                if (pos >= text.length()) return value;
                char op = text.charAt(pos);
                if (op != '*' && op != '/') return value;
                pos++;
                double right = power();
                if (op == '/' && right == 0) throw new IllegalArgumentException("division by zero");
                value = op == '*' ? value * right : value / right;
            }
        }

        private double power() {
            skip();
            if (pos < text.length() && text.charAt(pos) == '-') {
                pos++;
                return -power();
            }
            if (pos < text.length() && text.charAt(pos) == '(') {
                pos++;
                double value = sum();
                skip();
                if (pos >= text.length() || text.charAt(pos) != ')') throw new IllegalArgumentException("missing )");
                pos++;
                return value;
            }
            int begin = pos;
            while (pos < text.length() && (Character.isDigit(text.charAt(pos)) || text.charAt(pos) == '.')) pos++;
            if (begin == pos) throw new IllegalArgumentException("number expected");
            return Double.parseDouble(text.substring(begin, pos));
        }
    }

    static String rsi(Context context, LocalEngine engine, String prompt) throws Exception {
        int cycles = 2;
        int best = -1;
        StringBuilder detail = new StringBuilder();
        for (int i = 0; i < cycles; i++) {
            String answer = engine.generate("Improve this answer about: " + prompt, null);
            int score = answer.length() > 12 ? 2 : 1;
            if (answer.toLowerCase(Locale.ROOT).contains("because")) score += 1;
            detail.append("{\"cycle\":").append(i + 1).append(",\"score\":").append(score)
                    .append(",\"chars\":").append(answer.length()).append("}");
            if (i + 1 < cycles) detail.append(',');
            if (score > best) best = score;
        }
        SharedPreferences prefs = context.getSharedPreferences(PREFS, Context.MODE_PRIVATE);
        String state = "{\"prompt\":" + quote(prompt) + ",\"best_score\":" + best + "}";
        String hash = sha256(state);
        prefs.edit().putString("rsi_checkpoint", state).putString("rsi_hash", hash).apply();
        return "{\"ok\":true,\"promoted\":" + (best > 1) + ",\"best_score\":" + best
                + ",\"checkpoint_hash\":" + quote(hash) + ",\"cycles\":[" + detail + "]}";
    }

    static String train(Context context, String text) {
        SharedPreferences prefs = context.getSharedPreferences(PREFS, Context.MODE_PRIVATE);
        int count = prefs.getInt("train_examples", 0) + 1;
        String state = prefs.getString("train_digest", "") + sha256(text);
        String digest = sha256(state);
        prefs.edit().putInt("train_examples", count).putString("train_digest", digest).apply();
        return "{\"ok\":true,\"examples\":" + count + ",\"digest\":" + quote(digest)
                + ",\"weight_update\":false,\"mode\":\"prompt_adapter_demo\"}";
    }

    static File image(Context context, String prompt) throws Exception {
        int seed = prompt.hashCode();
        Bitmap bitmap = Bitmap.createBitmap(256, 256, Bitmap.Config.ARGB_8888);
        Canvas canvas = new Canvas(bitmap);
        Paint paint = new Paint();
        for (int y = 0; y < 16; y++) {
            for (int x = 0; x < 16; x++) {
                int h = Math.abs(seed + x * 37 + y * 91) % 360;
                paint.setColor(Color.HSVToColor(new float[]{h, 0.55f, 0.35f + ((x + y) % 4) * 0.12f}));
                canvas.drawRect(x * 16, y * 16, x * 16 + 16, y * 16 + 16, paint);
            }
        }
        File file = new File(context.getFilesDir(), "generated-image.png");
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        if (!bitmap.compress(Bitmap.CompressFormat.PNG, 100, bytes)) throw new IllegalStateException("png failed");
        FileOutputStream out = new FileOutputStream(file);
        bytes.writeTo(out);
        out.close();
        return file;
    }

    static String web(Context context, String url) throws Exception {
        SharedPreferences prefs = context.getSharedPreferences(PREFS, Context.MODE_PRIVATE);
        if (!prefs.getBoolean("web_opt_in", false)) {
            return "{\"ok\":false,\"error\":\"web tool is off; enable it in Settings\"}";
        }
        if (!url.startsWith("https://") && !url.startsWith("http://")) {
            return "{\"ok\":false,\"error\":\"only http(s) URLs are allowed\"}";
        }
        HttpURLConnection connection = (HttpURLConnection) new URL(url).openConnection();
        connection.setConnectTimeout(4000);
        connection.setReadTimeout(4000);
        connection.setRequestMethod("GET");
        int code = connection.getResponseCode();
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        if (code == 200) {
            byte[] buffer = new byte[4096];
            java.io.InputStream in = connection.getInputStream();
            int read;
            while ((read = in.read(buffer)) > 0 && out.size() < 8192) out.write(buffer, 0, Math.min(read, 8192 - out.size()));
            in.close();
        }
        connection.disconnect();
        return "{\"ok\":" + (code == 200) + ",\"status\":" + code + ",\"bytes\":" + out.size()
                + ",\"prompt_sent\":false,\"body\":" + quote(new String(out.toByteArray(), StandardCharsets.UTF_8)) + "}";
    }

    static String sha256(String text) {
        try {
            MessageDigest digest = MessageDigest.getInstance("SHA-256");
            byte[] bytes = digest.digest(text.getBytes(StandardCharsets.UTF_8));
            StringBuilder out = new StringBuilder();
            for (byte b : bytes) out.append(String.format(Locale.ROOT, "%02x", b & 0xff));
            return out.toString();
        } catch (Exception e) {
            throw new IllegalStateException("SHA-256 unavailable", e);
        }
    }
}
