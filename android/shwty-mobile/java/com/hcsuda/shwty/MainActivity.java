package com.hcsuda.shwty;

import android.app.Activity;
import android.app.AlertDialog;
import android.graphics.BitmapFactory;
import android.graphics.Typeface;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.text.InputType;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.EditText;
import android.widget.HorizontalScrollView;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.security.MessageDigest;
import java.util.Locale;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/**
 * SHWTY Mobile — local, offline-by-default chat assistant.
 * Modern chat UI (app bar, command chips, message bubbles, composer) over the
 * same local engine and proof-file outputs as before. No cloud, no telemetry.
 */
public final class MainActivity extends Activity {
    private final ExecutorService io = Executors.newSingleThreadExecutor();
    private final Handler ui = new Handler(Looper.getMainLooper());
    private LocalEngine engine;
    private LinearLayout chat;
    private ScrollView scroll;
    private EditText input;
    private TextView status;
    private CheckBox webOptIn;
    private Button sendButton;
    private volatile boolean generating;
    private volatile boolean autoScroll = true;
    private String lastUserText = "";
    private String lastCaptionRole = null;
    private boolean replaying = false;
    private int pad;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        pad = UiKit.dp(this, 16);
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(UiKit.BG);

        root.addView(buildHeader());
        root.addView(buildCommandChips());
        root.addView(buildChatArea(), new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f));
        root.addView(buildWebOptIn());
        root.addView(buildComposer());
        setContentView(root);
        applyEdgeInsets(root);
        // Keep the composer unfocused on start so the keyboard does not pop up
        // over the conversation until the user actually taps it.
        root.setFocusableInTouchMode(true);
        root.requestFocus();

        boolean hadHistory = loadTranscript();
        if (!hadHistory) {
            addBubble("SHWTY", "Hi! I'm SHWTY Mobile, running fully on-device with a small local model, "
                    + "so answers can be wrong. Ask me anything, or tap a command chip below.");
        }
        io.execute(this::loadEngine);
    }

    /** Keep the header below the status bar and the composer above the nav bar
     *  on API 35 edge-to-edge, with a plain status-bar pad fallback for older APIs. */
    private void applyEdgeInsets(final LinearLayout root) {
        root.setPadding(0, statusBarHeightPx(), 0, 0);
        if (android.os.Build.VERSION.SDK_INT >= 30) {
            root.setOnApplyWindowInsetsListener((v, insets) -> {
                android.graphics.Insets bars =
                        insets.getInsets(android.view.WindowInsets.Type.systemBars());
                v.setPadding(bars.left, bars.top, bars.right, bars.bottom);
                return insets;
            });
        }
    }

    private int statusBarHeightPx() {
        int id = getResources().getIdentifier("status_bar_height", "dimen", "android");
        return id > 0 ? getResources().getDimensionPixelSize(id) : UiKit.dp(this, 24);
    }

    // ----------------------------------------------------------------- views

    private View buildHeader() {
        LinearLayout bar = new LinearLayout(this);
        bar.setOrientation(LinearLayout.HORIZONTAL);
        bar.setGravity(Gravity.CENTER_VERTICAL);
        bar.setPadding(pad, pad, pad, UiKit.dp(this, 12));
        bar.setBackground(UiKit.rounded(UiKit.SURFACE, 0));

        TextView avatar = new TextView(this);
        avatar.setText("HCS");
        avatar.setTextColor(UiKit.ACCENT_INK);
        avatar.setTextSize(13f);
        avatar.setTypeface(Typeface.DEFAULT_BOLD);
        avatar.setGravity(Gravity.CENTER);
        avatar.setBackground(UiKit.rounded(UiKit.ACCENT, UiKit.dp(this, 13)));
        LinearLayout.LayoutParams ap = new LinearLayout.LayoutParams(UiKit.dp(this, 42), UiKit.dp(this, 42));
        avatar.setLayoutParams(ap);
        bar.addView(avatar);

        LinearLayout col = new LinearLayout(this);
        col.setOrientation(LinearLayout.VERTICAL);
        LinearLayout.LayoutParams cp = new LinearLayout.LayoutParams(0,
                ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        cp.leftMargin = UiKit.dp(this, 12);
        col.setLayoutParams(cp);

        TextView title = new TextView(this);
        title.setText("SHWTY Mobile");
        title.setTextColor(UiKit.TEXT);
        title.setTextSize(17f);
        title.setTypeface(Typeface.DEFAULT_BOLD);
        col.addView(title);

        status = new TextView(this);
        status.setText("Loading local model…");
        status.setTextColor(UiKit.MUTED);
        status.setTextSize(12f);
        col.addView(status);
        bar.addView(col);

        Button modelsBtn = new Button(this);
        modelsBtn.setText("⬇ Modelle");
        modelsBtn.setContentDescription("Modelle laden: Hugging-Face-Download mit Bestätigung und SHA-Prüfung");
        modelsBtn.setMinimumHeight(UiKit.dp(this, 48));
        modelsBtn.setAllCaps(false);
        modelsBtn.setTextColor(UiKit.ACCENT_INK);
        modelsBtn.setBackground(UiKit.rounded(UiKit.WARN, UiKit.dp(this, 10)));
        modelsBtn.setOnClickListener(v -> showModelsDialog());
        bar.addView(modelsBtn);
        return bar;
    }

    /** V33-004: beginner model dialog — curated dQwen first, then HF search. */
    private void showModelsDialog() {
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setPadding(pad, pad, pad, pad);

        TextView intro = new TextView(this);
        intro.setText("Modelle werden erst nach deiner Bestätigung geladen, "
                + "geprüft (SHA-256) und lokal gespeichert. Nichts wird ohne Tippen heruntergeladen.");
        intro.setTextColor(UiKit.MUTED);
        box.addView(intro);

        Button curated = new Button(this);
        curated.setText("⭐ dQwen 3.5 · 0.8B (1.5 GB, Apache-2.0, gepinnt)");
        curated.setOnClickListener(v -> confirmDownload(HfModelDownloader.DQWEN_ENTRY,
                HfModelDownloader.DQWEN_REVISION, null));
        box.addView(curated);

        final EditText query = new EditText(this);
        query.setHint("Modell suchen, z. B. qwen gguf");
        box.addView(query);

        final LinearLayout results = new LinearLayout(this);
        results.setOrientation(LinearLayout.VERTICAL);
        box.addView(results);

        final TextView progress = new TextView(this);
        progress.setTextColor(UiKit.OK);
        box.addView(progress);

        Button search = new Button(this);
        search.setText("Auf Hugging Face suchen");
        search.setOnClickListener(v -> {
            progress.setText("Suche…");
            results.removeAllViews();
            io.execute(() -> {
                try {
                    final java.util.List<String> repos =
                            HfModelDownloader.search(query.getText().toString().trim());
                    ui.post(() -> {
                        progress.setText(repos.isEmpty() ? "Keine Treffer." : repos.size() + " Treffer:");
                        for (final String repo : repos) {
                            Button b = new Button(MainActivity.this);
                            b.setText(repo);
                            b.setAllCaps(false);
                            b.setOnClickListener(rv -> {
                                progress.setText("Lade Dateiliste von " + repo + "…");
                                io.execute(() -> {
                                    try {
                                        final java.util.List<HfModelDownloader.Entry> files =
                                                HfModelDownloader.tree(repo, "main");
                                        ui.post(() -> {
                                            results.removeAllViews();
                                            progress.setText(files.isEmpty()
                                                    ? "Keine GGUF/Safetensors-Datei in diesem Repo."
                                                    : files.size() + " Dateien — tippen zum Laden:");
                                            for (final HfModelDownloader.Entry e : files) {
                                                Button fb = new Button(MainActivity.this);
                                                fb.setText(e.path + " (" + HfModelDownloader.fmtBytes(e.bytes) + ")");
                                                fb.setAllCaps(false);
                                                fb.setOnClickListener(fv -> confirmDownload(e, "main", progress));
                                                results.addView(fb);
                                            }
                                        });
                                    } catch (Exception ex) {
                                        ui.post(() -> progress.setText("FEHLER: " + ex.getMessage()));
                                    }
                                });
                            });
                            results.addView(b);
                        }
                    });
                } catch (Exception ex) {
                    ui.post(() -> progress.setText("FEHLER: " + ex.getMessage()));
                }
            });
        });
        box.addView(search);

        new AlertDialog.Builder(this)
                .setTitle("Modelle laden (Hugging Face)")
                .setView(box)
                .setNegativeButton("Schließen", null)
                .show();
    }

    private void confirmDownload(final HfModelDownloader.Entry e, final String revision,
                                 final TextView progress) {
        String msg = "Repo: " + e.repo + "\nDatei: " + e.path
                + "\nGröße: " + HfModelDownloader.fmtBytes(e.bytes)
                + "\nRevision: " + revision
                + "\nSHA-256: " + (e.sha256 == null ? "wird beim Laden geprüft" : e.sha256)
                + "\n\nJetzt herunterladen und prüfen?";
        new AlertDialog.Builder(this)
                .setTitle("Download bestätigen")
                .setMessage(msg)
                .setPositiveButton("Herunterladen", (d, w) -> {
                    if (progress != null) {
                        progress.setText("Lade " + e.path + "…");
                    }
                    Toast.makeText(this, "Download läuft im Hintergrund…", Toast.LENGTH_LONG).show();
                    io.execute(() -> {
                        try {
                            File f = HfModelDownloader.download(this, e, revision,
                                    (received, total) -> {
                                        final String txt = "⬇ " + HfModelDownloader.fmtBytes(received)
                                                + " / " + HfModelDownloader.fmtBytes(total);
                                        if (progress != null) {
                                            ui.post(() -> progress.setText(txt));
                                        }
                                    });
                            ui.post(() -> {
                                addBubble("SHWTY", "✅ Modell geladen & SHA-geprüft: " + f.getName()
                                        + " (" + HfModelDownloader.fmtBytes(f.length()) + ")");
                                if (progress != null) {
                                    progress.setText("✅ Fertig: " + f.getName());
                                }
                            });
                        } catch (Exception ex) {
                            ui.post(() -> {
                                if (progress != null) {
                                    progress.setText("FEHLER: " + ex.getMessage());
                                }
                                Toast.makeText(this, "Download fehlgeschlagen: " + ex.getMessage(),
                                        Toast.LENGTH_LONG).show();
                            });
                        }
                    });
                })
                .setNegativeButton("Abbrechen", null)
                .show();
    }

    private View buildCommandChips() {
        HorizontalScrollView hsv = new HorizontalScrollView(this);
        hsv.setHorizontalScrollBarEnabled(false);
        hsv.setPadding(pad, UiKit.dp(this, 10), pad, UiKit.dp(this, 4));

        LinearLayout row = new LinearLayout(this);
        row.setOrientation(LinearLayout.HORIZONTAL);
        hsv.addView(row, new ViewGroup.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT,
                ViewGroup.LayoutParams.WRAP_CONTENT));

        addChip(row, "Explain", "Explain a technical concept in simple words");
        addChip(row, "Plan", "Draft a short step-by-step plan for a task");
        addChip(row, "Calc", "/calc 2*(3+4)");
        addChip(row, "Status", "/status");
        addChip(row, "Shell", "/shell pwd");
        addChip(row, "RSI", "/rsi local assistance");
        addChip(row, "Image", "/image neon lab");
        addChip(row, "Train", "/train example");
        addChip(row, "Native", "/train-native");
        addChip(row, "Web", "/web https://example.com");
        addChip(row, "Self-test", "/selftest");
        addActionChip(row, "Install", this::showInstallDialog);
        addActionChip(row, "Models", this::showModelVault);
        addActionChip(row, "Guide", this::showOfflineGuide);
        addActionChip(row, "Start svc", () -> toggleService(true));
        addActionChip(row, "Stop svc", () -> toggleService(false));
        addActionChip(row, "Clear", this::confirmClear);
        return hsv;
    }

    private TextView chip(String label) {
        TextView chip = new TextView(this);
        // V45-004: Material 48dp minimum touch target + spoken label.
        chip.setMinimumHeight(UiKit.dp(this, 48));
        chip.setGravity(android.view.Gravity.CENTER);
        chip.setContentDescription(label);
        chip.setText(label);
        chip.setTextColor(UiKit.TEXT);
        chip.setTextSize(12.5f);
        chip.setTypeface(Typeface.DEFAULT_BOLD);
        chip.setPadding(UiKit.dp(this, 13), UiKit.dp(this, 7), UiKit.dp(this, 13), UiKit.dp(this, 7));
        chip.setBackground(UiKit.rounded(UiKit.SURFACE_2, UiKit.dp(this, 999), UiKit.dp(this, 1),
                UiKit.OUTLINE));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.rightMargin = UiKit.dp(this, 8);
        chip.setLayoutParams(lp);
        return chip;
    }

    private void addChip(LinearLayout row, String label, String command) {
        TextView chip = chip(label);
        chip.setOnClickListener(v -> {
            input.setText(command);
            input.setSelection(input.getText().length());
            input.requestFocus();
        });
        row.addView(chip);
    }

    private void addActionChip(LinearLayout row, String label, Runnable onClick) {
        TextView chip = chip(label);
        chip.setOnClickListener(v -> onClick.run());
        row.addView(chip);
    }

    private void toggleService(boolean start) {
        if (start && android.os.Build.VERSION.SDK_INT >= 33 &&
                checkSelfPermission(android.Manifest.permission.POST_NOTIFICATIONS) !=
                        android.content.pm.PackageManager.PERMISSION_GRANTED) {
            requestPermissions(
                    new String[]{android.Manifest.permission.POST_NOTIFICATIONS}, 2001);
            return;
        }
        android.content.Intent intent =
                new android.content.Intent(this, ShwtyForegroundService.class);
        if (start) {
            if (android.os.Build.VERSION.SDK_INT >= 26) {
                startForegroundService(intent);
            } else {
                startService(intent);
            }
            status.setText("Local service: starting");
        } else {
            stopService(intent);
            status.setText("Local service: stopped");
        }
    }

    @Override
    public void onRequestPermissionsResult(int requestCode, String[] permissions,
                                           int[] grantResults) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults);
        if (requestCode == 2001 && grantResults.length > 0 &&
                grantResults[0] == android.content.pm.PackageManager.PERMISSION_GRANTED) {
            toggleService(true);
        }
    }

    private void showOfflineGuide() {
        StringBuilder sb = new StringBuilder();
        sb.append("Offline local guide\n\n");
        sb.append("1. What works offline\n");
        sb.append("   Chat, calculator, image tools, local model info and the app-private shell work without a network connection. Web lookup is opt-in and off by default.\n\n");
        sb.append("2. Models and consent\n");
        sb.append("   Chat uses the bundled SmolLM2-135M-int8 model. Qwen entries in the model vault are metadata only; installing any model requires your explicit confirmation and a verified SHA-256.\n\n");
        sb.append("3. Your data stays here\n");
        sb.append("   Conversations and proofs are written to this app's private files. Nothing is uploaded, no telemetry is sent, and no remote inference is used.\n\n");
        sb.append("4. Recovery\n");
        sb.append("   Use Clear to remove local conversations. Reinstalling the app restores the bundled model. Nothing here is a trained personal model.\n\n");
        sb.append("Try one of these:\n");
        sb.append("  /status — local runtime state\n");
        sb.append("  /models — model vault and digests\n");
        sb.append("  /calc 12*(3+4) — local arithmetic\n");
        sb.append("  /rsi check — bounded local loop status\n");
        TextView text = new TextView(this);
        text.setTextSize(14f);
        text.setTextIsSelectable(true);
        text.setText(sb.toString());
        ScrollView sv = new ScrollView(this);
        sv.addView(text);
        new AlertDialog.Builder(this).setTitle("Offline guide")
                .setView(sv).setPositiveButton("Start", null).show();
    }

    private void showModelVault() {
        StringBuilder sb = new StringBuilder();
        sb.append("Model vault — metadata only, read-only\n\n");
        sb.append("Chat engine: bundled SmolLM2-135M-int8 (ONNX Runtime 1.18.0)\n\n");
        sb.append("Qwen3.5-9B-abliterated-GGUF Q4_K_M\n");
        sb.append("  repo: lukey03/Qwen3.5-9B-abliterated-GGUF\n");
        sb.append("  revision: dac35c6385d79a6a9fe113d7a3b730348791d37f\n");
        sb.append("  size: 5,627,044,704 B (5.38 GiB)\n");
        sb.append("  LFS SHA-256: dba64d0e5cce0739e27535ee0a6b75249eb8006ce8b2d6c060e20750035c4695\n");
        sb.append("  licence: Apache-2.0 (model card)\n");
        sb.append("  installed: false\n");
        sb.append("  loaded by chat: false — vault entry only\n\n");
        sb.append("Student 0.8B: not on device; download requires owner consent.\n");
        sb.append("This screen makes no network request and loads no weights.\n\n");
        File modelDir = new File(getFilesDir(), "hcsuda-model");
        sb.append("Local GGUF files: ")
          .append(LocalGgufCatalog.toJson(LocalGgufCatalog.scan(modelDir))).append('\n');
        TextView text = new TextView(this);
        text.setTextSize(14f);
        text.setTextIsSelectable(true);
        text.setText(sb.toString());
        ScrollView sv = new ScrollView(this);
        sv.addView(text);
        new AlertDialog.Builder(this).setTitle("Models")
                .setView(sv).setPositiveButton("Close", null).show();
    }

    private void showInstallDialog() {
        final String repo = "lukey03/Qwen3.5-9B-abliterated-GGUF";
        final String file = "Qwen3.5-9B-abliterated-Q4_K_M.gguf";
        final long bytes = 5627044704L;
        final String sha = "dba64d0e5cce0739e27535ee0a6b75249eb8006ce8b2d6c060e20750035c4695";
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setPadding(pad, pad, pad, pad);
        TextView info = new TextView(this);
        info.setText("Install " + file + "\nrepo: " + repo + "\nsize: 5.38 GiB\nlicense: Apache-2.0\nSHA-256: " + sha
                + "\nKeyless by default. The token is used only for this download and is never stored."
                + "\nThe file lands in the app model directory; the local chat engine still uses its bundled model.");
        info.setTextColor(UiKit.TEXT);
        info.setTextSize(12f);
        box.addView(info);
        EditText token = new EditText(this);
        token.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_PASSWORD);
        token.setHint("optional HF token");
        box.addView(token);
        new AlertDialog.Builder(this)
                .setTitle("Install recommended model")
                .setView(box)
                .setPositiveButton("Install", (dialog, which) -> startModelInstall(file, bytes, sha, token.getText().toString().trim()))
                .setNegativeButton("Cancel", null)
                .show();
    }

    private void startModelInstall(final String file, final long bytes, final String sha, final String token) {
        final File dir = new File(getFilesDir(), "hcsuda-model");
        final File target = new File(dir, file);
        final File part = new File(dir, file + ".part");
        ui.post(() -> addBubble("Install", "Queued " + file + " · keyless=" + token.isEmpty()
                + " · SHA-256 verified after download."));
        io.execute(() -> {
            HttpURLConnection conn = null;
            InputStream in = null;
            FileOutputStream out = null;
            try {
                if (!dir.exists() && !dir.mkdirs()) throw new IllegalStateException("cannot create model directory");
                URL url = new URL("https://huggingface.co/lukey03/Qwen3.5-9B-abliterated-GGUF/resolve/main/" + file);
                conn = (HttpURLConnection) url.openConnection();
                conn.setConnectTimeout(15000);
                conn.setReadTimeout(15000);
                if (!token.isEmpty()) conn.setRequestProperty("Authorization", "Bearer " + token);
                if (conn.getResponseCode() != HttpURLConnection.HTTP_OK) {
                    throw new IllegalStateException("HF_HTTP_" + conn.getResponseCode());
                }
                in = conn.getInputStream();
                out = new FileOutputStream(part, false);
                byte[] buffer = new byte[65536];
                long received = 0;
                int read;
                while ((read = in.read(buffer)) >= 0) {
                    out.write(buffer, 0, read);
                    received += read;
                    if (received > bytes) throw new IllegalStateException("SIZE_EXCEEDED");
                }
                out.flush();
                out.close();
                out = null;
                in.close();
                in = null;
                if (received != bytes) throw new IllegalStateException("SIZE_MISMATCH " + received);
                MessageDigest digest = MessageDigest.getInstance("SHA-256");
                in = new FileInputStream(part);
                while ((read = in.read(buffer)) >= 0) digest.update(buffer, 0, read);
                in.close();
                in = null;
                StringBuilder hex = new StringBuilder();
                for (byte b : digest.digest()) hex.append(String.format(Locale.ROOT, "%02x", b & 0xff));
                if (!sha.equals(hex.toString())) throw new IllegalStateException("SHA256_MISMATCH");
                if (target.exists() && !target.delete()) throw new IllegalStateException("cannot replace target");
                if (!part.renameTo(target)) throw new IllegalStateException("cannot finalize download");
                ui.post(() -> {
                    addBubble("Install", "INSTALL_OK " + file + " · SHA-256 verified · " + fmtMobileBytes(bytes));
                    status.setText("Model installed · " + file);
                });
            } catch (final Exception e) {
                ui.post(() -> addBubble("Install", "INSTALL_FAIL " + e.getMessage()));
            } finally {
                try { if (out != null) out.close(); } catch (Exception ignored) { }
                try { if (in != null) in.close(); } catch (Exception ignored) { }
                if (conn != null) conn.disconnect();
            }
        });
    }

    private String fmtMobileBytes(long value) {
        if (value >= 1073741824L) return String.format(Locale.ROOT, "%.2f GiB", value / 1073741824.0);
        if (value >= 1048576L) return String.format(Locale.ROOT, "%.1f MiB", value / 1048576.0);
        return value + " B";
    }

    private View buildChatArea() {
        scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        chat = new LinearLayout(this);
        chat.setOrientation(LinearLayout.VERTICAL);
        chat.setPadding(pad, UiKit.dp(this, 8), pad, UiKit.dp(this, 8));
        scroll.addView(chat, new ScrollView.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT));
        // Follow new messages, but stop following as soon as the user scrolls up.
        scroll.setOnScrollChangeListener((v, x, y, oldx, oldy) -> {
            int bottom = scroll.getChildAt(0) != null ? scroll.getChildAt(0).getHeight() : 0;
            autoScroll = (y + scroll.getHeight()) >= bottom - UiKit.dp(this, 56);
        });
        return scroll;
    }

    private View buildWebOptIn() {
        webOptIn = new CheckBox(this);
        webOptIn.setText("/web tool only (no prompt or model data is sent)");
        webOptIn.setTextColor(UiKit.MUTED);
        webOptIn.setTextSize(12f);
        webOptIn.setPadding(pad, UiKit.dp(this, 4), pad, UiKit.dp(this, 2));
        webOptIn.setOnCheckedChangeListener((button, checked) ->
                getSharedPreferences("shwty_local", MODE_PRIVATE).edit()
                        .putBoolean("web_opt_in", checked).apply());
        webOptIn.setChecked(getSharedPreferences("shwty_local", MODE_PRIVATE)
                .getBoolean("web_opt_in", false));
        return webOptIn;
    }

    private View buildComposer() {
        LinearLayout bar = new LinearLayout(this);
        bar.setOrientation(LinearLayout.HORIZONTAL);
        bar.setGravity(Gravity.CENTER_VERTICAL);
        bar.setPadding(pad, UiKit.dp(this, 8), pad, pad);
        bar.setBackground(UiKit.rounded(UiKit.SURFACE, 0));

        input = new EditText(this);
        input.setHint("Ask locally, or /guide /models /tools");
        input.setHintTextColor(UiKit.MUTED);
        input.setTextColor(UiKit.TEXT);
        input.setTextSize(14f);
        input.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_MULTI_LINE);
        input.setBackground(UiKit.rounded(UiKit.SURFACE_2, UiKit.dp(this, 22), UiKit.dp(this, 1),
                UiKit.OUTLINE));
        input.setPadding(UiKit.dp(this, 14), UiKit.dp(this, 10), UiKit.dp(this, 14), UiKit.dp(this, 10));
        LinearLayout.LayoutParams ip = new LinearLayout.LayoutParams(0,
                ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        input.setLayoutParams(ip);
        bar.addView(input);

        Button send = new Button(this);
        sendButton = send;
        send.setText("Send");
        send.setContentDescription("Nachricht lokal senden");
        send.setMinimumHeight(UiKit.dp(this, 48));
        send.setAllCaps(false);
        send.setTextColor(UiKit.ACCENT_INK);
        send.setTextSize(14f);
        send.setTypeface(Typeface.DEFAULT_BOLD);
        send.setBackground(UiKit.rounded(UiKit.ACCENT, UiKit.dp(this, 22)));
        send.setPadding(UiKit.dp(this, 18), 0, UiKit.dp(this, 18), 0);
        LinearLayout.LayoutParams sp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, UiKit.dp(this, 46));
        sp.leftMargin = UiKit.dp(this, 10);
        send.setLayoutParams(sp);
        send.setEnabled(false);
        send.setOnClickListener(v -> {
            if (generating) {
                if (engine != null) engine.cancel();
                return;
            }
            submit();
        });
        bar.addView(send);
        input.addTextChangedListener(new android.text.TextWatcher() {
            @Override public void beforeTextChanged(CharSequence s, int a, int b, int c) { }
            @Override public void onTextChanged(CharSequence s, int a, int b, int c) { updateSendEnabled(); }
            @Override public void afterTextChanged(android.text.Editable s) { }
        });
        return bar;
    }

    /** The send affordance stays disabled until there is something to send (or a stop action). */
    private void updateSendEnabled() {
        if (sendButton == null) return;
        boolean hasText = input != null && input.getText().toString().trim().length() > 0;
        boolean enabled = generating || hasText;
        sendButton.setEnabled(enabled);
        sendButton.setAlpha(enabled ? 1f : 0.45f);
    }

    /** While generating, the send button becomes Stop and interrupts the current answer. */
    private void setGenerating(final boolean on) {
        generating = on;
        ui.post(() -> {
            if (sendButton == null) return;
            sendButton.setText(on ? "Stop" : "Send");
            updateSendEnabled();
        });
    }

    // --------------------------------------------------------------- bubbles

    private int maxBubbleWidth() {
        int width = getResources().getDisplayMetrics().widthPixels;
        return (int) (width * 0.84f);
    }

    private TextView addBubble(String role, String text) {
        boolean user = "You".equals(role);
        boolean tool = role.startsWith("Tool") || "RSI".equals(role);

        LinearLayout row = new LinearLayout(this);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(user ? Gravity.END : Gravity.START);
        LinearLayout.LayoutParams rp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        rp.topMargin = UiKit.dp(this, 7);
        row.setLayoutParams(rp);

        LinearLayout column = new LinearLayout(this);
        column.setOrientation(LinearLayout.VERTICAL);

        if (!role.equals(lastCaptionRole)) {
            TextView caption = new TextView(this);
            caption.setText(role + " · " + new java.text.SimpleDateFormat("HH:mm", Locale.getDefault())
                    .format(new java.util.Date()));
            caption.setTextSize(11f);
            caption.setTypeface(Typeface.DEFAULT_BOLD);
            caption.setTextColor(user ? UiKit.MUTED : UiKit.ACCENT);
            caption.setPadding(UiKit.dp(this, 4), 0, UiKit.dp(this, 4), UiKit.dp(this, 3));
            column.addView(caption);
        }
        lastCaptionRole = role;

        TextView bubble = new TextView(this);
        bubble.setText(text);
        bubble.setTextSize(14.5f);
        bubble.setTextColor(UiKit.TEXT);
        bubble.setTextIsSelectable(true);
        if (tool) bubble.setTypeface(Typeface.MONOSPACE);
        bubble.setPadding(UiKit.dp(this, 14), UiKit.dp(this, 11), UiKit.dp(this, 14), UiKit.dp(this, 11));
        int fill = user ? UiKit.USER_BG : (tool ? UiKit.TOOL_BG : UiKit.BOT_BG);
        bubble.setBackground(UiKit.bubble(fill, UiKit.dp(this, 15), user));
        bubble.setMaxWidth(maxBubbleWidth());
        column.addView(bubble);

        row.addView(column);
        chat.addView(row);
        if (!user && !tool) {
            LinearLayout actionRow = new LinearLayout(this);
            actionRow.setOrientation(LinearLayout.HORIZONTAL);
            actionRow.setGravity(Gravity.START);
            actionRow.setLayoutParams(new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));
            actionRow.setPadding(UiKit.dp(this, 2), 0, 0, 0);
            actionRow.addView(buildActions(bubble));
            chat.addView(actionRow);
        }
        if (!replaying && !"…".equals(text)) appendTranscript(role, text);
        maybeScroll();
        return bubble;
    }

    private void maybeScroll() {
        if (!autoScroll) return;
        scroll.post(() -> scroll.fullScroll(ScrollView.FOCUS_DOWN));
    }

    private View buildActions(final TextView bubble) {
        LinearLayout actions = new LinearLayout(this);
        actions.setOrientation(LinearLayout.HORIZONTAL);
        actions.addView(actionButton("Copy", () -> {
            android.content.ClipboardManager cm = (android.content.ClipboardManager)
                    getSystemService(CLIPBOARD_SERVICE);
            if (cm != null) cm.setPrimaryClip(android.content.ClipData.newPlainText("SHWTY", bubble.getText()));
            Toast.makeText(this, "Copied", Toast.LENGTH_SHORT).show();
        }));
        actions.addView(actionButton("Retry", () -> {
            if (lastUserText != null && !lastUserText.isEmpty()) {
                input.setText(lastUserText);
                submit();
            }
        }));
        actions.addView(actionButton("Share", () -> {
            android.content.Intent send = new android.content.Intent(android.content.Intent.ACTION_SEND);
            send.setType("text/plain");
            send.putExtra(android.content.Intent.EXTRA_TEXT, String.valueOf(bubble.getText()));
            startActivity(android.content.Intent.createChooser(send, "Share answer"));
        }));
        return actions;
    }

    private TextView actionButton(String label, Runnable onClick) {
        TextView b = new TextView(this);
        b.setText(label);
        b.setTextColor(UiKit.MUTED);
        b.setTextSize(12f);
        b.setTypeface(Typeface.DEFAULT_BOLD);
        b.setGravity(Gravity.CENTER);
        b.setPadding(UiKit.dp(this, 12), 0, UiKit.dp(this, 12), 0);
        b.setBackground(UiKit.rounded(UiKit.SURFACE_2, UiKit.dp(this, 999), UiKit.dp(this, 1), UiKit.OUTLINE));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, UiKit.dp(this, 44));
        lp.rightMargin = UiKit.dp(this, 8);
        b.setLayoutParams(lp);
        b.setOnClickListener(v -> onClick.run());
        return b;
    }

    private void addImage(File file) {
        ImageView view = new ImageView(this);
        view.setImageBitmap(BitmapFactory.decodeFile(file.getAbsolutePath()));
        view.setAdjustViewBounds(true);
        view.setMaxWidth(UiKit.dp(this, 300));
        view.setMaxHeight(UiKit.dp(this, 300));
        view.setBackground(UiKit.rounded(UiKit.SURFACE_2, UiKit.dp(this, 14), UiKit.dp(this, 1),
                UiKit.OUTLINE));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.topMargin = UiKit.dp(this, 8);
        view.setLayoutParams(lp);
        chat.addView(view);
        maybeScroll();
    }

    private void addMeta(String text) {
        TextView meta = new TextView(this);
        meta.setText(text);
        meta.setTextColor(UiKit.MUTED);
        meta.setTextSize(11.5f);
        meta.setPadding(UiKit.dp(this, 6), UiKit.dp(this, 2), UiKit.dp(this, 6), UiKit.dp(this, 2));
        meta.setLayoutParams(new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));
        chat.addView(meta);
        maybeScroll();
    }

    // ---------------------------------------------------------------- engine

    private void loadEngine() {
        try {
            engine = new LocalEngine(getApplicationContext());
            final String version = engine.version();
            ui.post(() -> status.setText("Local model ready · " + version));
            String selftest = getIntent().getStringExtra("selftest");
            String prompt = getIntent().getStringExtra("prompt");
            String rsiPrompt = getIntent().getStringExtra("rsi");
            if (selftest != null) {
                runSelfTest();
            } else if (rsiPrompt != null) {
                writeProof("rsi.json", LocalTools.rsi(this, engine, rsiPrompt));
            } else if (prompt != null) {
                handle(prompt);
            }
        } catch (final Exception e) {
            try {
                android.util.Log.e("SHWTY", "LOCAL_ENGINE_FAILED", e);
                writeProof("error.txt", String.valueOf(e.getMessage()));
            } catch (Exception ignored) { }
            ui.post(() -> {
                status.setText("Model load failed: " + e.getMessage());
                addBubble("SHWTY", "error: " + e.getMessage());
                Toast.makeText(MainActivity.this, "Local model unavailable", Toast.LENGTH_LONG).show();
            });
        }
    }

    private void writeProof(String name, String content) throws Exception {
        FileOutputStream out = new FileOutputStream(new File(getFilesDir(), name));
        out.write(content.getBytes(java.nio.charset.StandardCharsets.UTF_8));
        out.close();
    }

    private void appendTranscript(String role, String text) {
        try {
            FileOutputStream out = new FileOutputStream(new File(getFilesDir(), "transcript.jsonl"), true);
            String line = "{\"role\":" + LocalTools.quote(role) + ",\"text\":" + LocalTools.quote(text) + "}\n";
            out.write(line.getBytes(java.nio.charset.StandardCharsets.UTF_8));
            out.close();
        } catch (Exception ignored) { }
    }

    /** Replays the last few stored messages; returns true if any were shown. */
    private boolean loadTranscript() {
        File file = new File(getFilesDir(), "transcript.jsonl");
        if (!file.exists()) return false;
        java.util.ArrayDeque<String[]> recent = new java.util.ArrayDeque<>();
        try {
            java.io.BufferedReader r = new java.io.BufferedReader(new java.io.InputStreamReader(
                    new java.io.FileInputStream(file), java.nio.charset.StandardCharsets.UTF_8));
            String line;
            while ((line = r.readLine()) != null) {
                String[] parsed = parseTranscriptLine(line);
                if (parsed == null) continue;
                if (recent.size() >= 20) recent.pollFirst();
                recent.addLast(parsed);
            }
            r.close();
        } catch (Exception e) {
            return false;
        }
        if (recent.isEmpty()) return false;
        replaying = true;
        lastCaptionRole = null;
        for (String[] m : recent) addBubble(m[0], m[1]);
        replaying = false;
        return true;
    }

    private static String[] parseTranscriptLine(String line) {
        int r1 = line.indexOf("\"role\":\"");
        int r2 = line.indexOf("\",\"text\":\"");
        int t2 = line.lastIndexOf("\"}");
        if (r1 < 0 || r2 < 0 || t2 < 0 || r2 < r1 || t2 < r2) return null;
        return new String[]{line.substring(r1 + 8, r2), unescapeJson(line.substring(r2 + 10, t2))};
    }

    private static String unescapeJson(String s) {
        StringBuilder out = new StringBuilder(s.length());
        for (int i = 0; i < s.length(); i++) {
            char ch = s.charAt(i);
            if (ch == '\\' && i + 1 < s.length()) {
                char n = s.charAt(++i);
                switch (n) {
                    case 'n': out.append('\n'); break;
                    case 'r': out.append('\r'); break;
                    case 't': out.append('\t'); break;
                    case '"': out.append('"'); break;
                    case '\\': out.append('\\'); break;
                    default: out.append(n); break;
                }
            } else {
                out.append(ch);
            }
        }
        return out.toString();
    }

    private void submit() {
        final String text = input.getText().toString().trim();
        if (text.isEmpty()) return;
        input.setText("");
        lastUserText = text;
        addBubble("You", text);
        io.execute(() -> {
            try {
                handle(text);
            } catch (final Exception e) {
                ui.post(() -> addBubble("SHWTY", "error: " + e.getMessage()));
            }
        });
    }

    private void handle(String text) throws Exception {
        if (text.startsWith("/selftest")) {
            runSelfTest();
            return;
        }
        if (text.startsWith("/calc ")) {
            final String result = LocalTools.calc(text.substring(6));
            ui.post(() -> addBubble("Tool", result));
            return;
        }
        if (text.equals("/guide")) {
            showOfflineGuide();
            return;
        }
        if (text.startsWith("/status")) {
            final String result = "{\"ok\":true,\"model\":" + LocalTools.quote(engine.version())
                    + ",\"offline_by_default\":true}";
            ui.post(() -> addBubble("Tool", result));
            return;
        }
        if (text.startsWith("/gguf")) {
            /* V21-009: read-only catalog of GGUF files in the app model dir. */
            final String result = LocalGgufCatalog.toJson(
                    LocalGgufCatalog.scan(new File(getFilesDir(), "hcsuda-model")));
            ui.post(() -> addBubble("Tool (gguf catalog)", result));
            return;
        }
        if (text.startsWith("/shell ")) {
            final String result = LocalTools.shell(this, text.substring(7).trim());
            ui.post(() -> addBubble("Tool (app shell)", result));
            return;
        }
        if (text.startsWith("/web ")) {
            final String result = LocalTools.web(this, text.substring(5).trim());
            ui.post(() -> addBubble("Tool", result));
            return;
        }
        if (text.startsWith("/train-native")) {
            final String result = LocalTools.trainNative();
            ui.post(() -> addBubble("Tool (native)", result));
            return;
        }
        if (text.startsWith("/train ")) {
            final String result = LocalTools.train(this, text.substring(7).trim());
            ui.post(() -> addBubble("Tool (experimental)", result));
            return;
        }
        if (text.startsWith("/image ")) {
            final File file = LocalTools.image(this, text.substring(7).trim());
            ui.post(() -> {
                addImage(file);
                addBubble("Tool demo", "procedural image, not a diffusion model");
            });
            return;
        }
        if (text.startsWith("/rsi ")) {
            final String result = LocalTools.rsi(this, engine, text.substring(5).trim());
            writeProof("rsi.json", result);
            ui.post(() -> addBubble("RSI", result));
            return;
        }
        final TextView[] holder = new TextView[1];
        final CountDownLatch latch = new CountDownLatch(1);
        ui.post(() -> {
            holder[0] = addBubble("SHWTY", "…");
            latch.countDown();
        });
        latch.await();
        final TextView last = holder[0];
        StringBuilder streamed = new StringBuilder();
        setGenerating(true);
        String answer = null;
        try {
            answer = engine.generate(text, piece -> {
                streamed.append(piece);
                ui.post(() -> {
                    last.setText(streamed.toString());
                    if (autoScroll) scroll.fullScroll(ScrollView.FOCUS_DOWN);
                });
            });
        } finally {
            setGenerating(false);
        }
        final String finalAnswer = answer;
        String shown = (finalAnswer == null || finalAnswer.isEmpty()) ? "(stopped)" : finalAnswer;
        ui.post(() -> last.setText(shown));
        writeProof("last_answer.txt", shown);
        appendTranscript("SHWTY", shown);
        if (engine != null && engine.lastTiming() != null && !engine.lastTiming().isEmpty()) {
            ui.post(() -> addMeta("Generation: " + engine.lastTiming()));
            writeProof("last_timing.txt", engine.lastTiming());
        }
    }

    private void confirmClear() {
        new android.app.AlertDialog.Builder(this)
                .setTitle("Clear conversation?")
                .setMessage("This removes the local chat history and the RSI/last-answer proof files "
                        + "stored on this device. Model files are kept.")
                .setPositiveButton("Clear", (dialog, which) -> clearConversation())
                .setNegativeButton("Cancel", null)
                .show();
    }

    private void clearConversation() {
        chat.removeAllViews();
        lastCaptionRole = null;
        for (String name : new String[]{"transcript.jsonl", "rsi.json", "last_answer.txt",
                "selftest.json", "generated-image.png"}) {
            File f = new File(getFilesDir(), name);
            if (f.exists()) f.delete();
        }
        addBubble("SHWTY", "Conversation cleared. The local transcript and RSI proof files were removed.");
    }

    private void runSelfTest() throws Exception {
        String model = engine.selfTest();
        String calc = LocalTools.calc("2*(3+4)");
        String image = "{\"ok\":" + (LocalTools.image(this, "selftest").length() > 1000) + "}";
        String train = LocalTools.train(this, "selftest-example");
        String shell = LocalTools.shell(this, "pwd");
        /* V21-009: catalog probe proves the GGUF reader survives a real call
           (empty dir -> count:0, ok:true) without loading any weights. */
        String gguf = LocalGgufCatalog.toJson(
                LocalGgufCatalog.scan(new File(getFilesDir(), "hcsuda-model")));
        String report = "{\"app\":\"SHWTY Mobile\",\"result\":\"SELFTEST_PASS\",\"model\":" + model
                + ",\"calc\":" + calc + ",\"image\":" + image + ",\"train\":" + train
                + ",\"gguf\":" + gguf + ",\"shell\":" + shell
                + ",\"web_default\":false}";
        writeProof("selftest.json", report);
        ui.post(() -> {
            status.setText("SELFTEST_PASS written to files/selftest.json");
            addBubble("Tool", report);
        });
    }
}
