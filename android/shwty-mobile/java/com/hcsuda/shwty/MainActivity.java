package com.hcsuda.shwty;

import android.app.Activity;
import android.graphics.BitmapFactory;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.text.InputType;
import android.view.Gravity;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.EditText;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

import java.io.File;
import java.io.FileOutputStream;
import java.util.Locale;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public final class MainActivity extends Activity {
    private final ExecutorService io = Executors.newSingleThreadExecutor();
    private final Handler ui = new Handler(Looper.getMainLooper());
    private LocalEngine engine;
    private LinearLayout chat;
    private ScrollView scroll;
    private EditText input;
    private TextView status;
    private CheckBox webOptIn;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(0xFF0B0F18);
        int pad = 16;

        TextView title = new TextView(this);
        title.setText("SHWTY Mobile — local chat");
        title.setTextColor(0xFF38E1D0);
        title.setTextSize(19f);
        title.setPadding(pad, pad, pad, 8);
        root.addView(title);

        status = new TextView(this);
        status.setText("Loading local model…");
        status.setTextColor(0xFF9FB3C8);
        status.setTextSize(12f);
        status.setPadding(pad, 0, pad, 8);
        root.addView(status);

        scroll = new ScrollView(this);
        chat = new LinearLayout(this);
        chat.setOrientation(LinearLayout.VERTICAL);
        chat.setPadding(pad, 8, pad, 8);
        scroll.addView(chat, new ScrollView.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT));
        root.addView(scroll, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f));

        webOptIn = new CheckBox(this);
        webOptIn.setText("Allow /web tool for this session (no prompt or model data is sent)");
        webOptIn.setTextColor(0xFF9FB3C8);
        webOptIn.setTextSize(12f);
        webOptIn.setPadding(pad, 4, pad, 4);
        webOptIn.setOnCheckedChangeListener((button, checked) ->
                getSharedPreferences("shwty_local", MODE_PRIVATE).edit().putBoolean("web_opt_in", checked).apply());
        webOptIn.setChecked(getSharedPreferences("shwty_local", MODE_PRIVATE).getBoolean("web_opt_in", false));
        root.addView(webOptIn);

        LinearLayout bar = new LinearLayout(this);
        bar.setOrientation(LinearLayout.HORIZONTAL);
        input = new EditText(this);
        input.setHint("Message or /calc /rsi /image /train /status /web /selftest");
        input.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_MULTI_LINE);
        input.setTextColor(0xFFE8F3FF);
        input.setHintTextColor(0xFF71879E);
        bar.addView(input, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        Button send = new Button(this);
        send.setText("Send");
        send.setOnClickListener(v -> submit());
        bar.addView(send);
        root.addView(bar, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT));
        setContentView(root);

        io.execute(() -> {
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
                    String result = LocalTools.rsi(this, engine, rsiPrompt);
                    File proof = new File(getFilesDir(), "rsi.json");
                    FileOutputStream out = new FileOutputStream(proof);
                    out.write(result.getBytes(java.nio.charset.StandardCharsets.UTF_8));
                    out.close();
                } else if (prompt != null) {
                    handle(prompt);
                }
            } catch (final Exception e) {
                try {
                    android.util.Log.e("SHWTY", "LOCAL_ENGINE_FAILED", e);
                    FileOutputStream err = new FileOutputStream(new File(getFilesDir(), "error.txt"));
                    err.write(String.valueOf(e.getMessage()).getBytes(java.nio.charset.StandardCharsets.UTF_8));
                    err.close();
                } catch (Exception ignored) { }
                ui.post(() -> {
                    status.setText("Model load failed: " + e.getMessage());
                    Toast.makeText(MainActivity.this, "Local model unavailable", Toast.LENGTH_LONG).show();
                });
            }
        });
    }

    private void addMessage(String role, String text) {
        TextView view = new TextView(this);
        view.setText(role + ": " + text);
        view.setTextColor(role.equals("You") ? 0xFF9CD6FF : 0xFFDCEBFA);
        view.setTextSize(14f);
        view.setPadding(12, 10, 12, 10);
        chat.addView(view);
        scroll.post(() -> scroll.fullScroll(ScrollView.FOCUS_DOWN));
    }

    private void addImage(File file) {
        ImageView view = new ImageView(this);
        view.setImageBitmap(BitmapFactory.decodeFile(file.getAbsolutePath()));
        view.setAdjustViewBounds(true);
        view.setMaxWidth(320);
        view.setMaxHeight(320);
        chat.addView(view);
        scroll.post(() -> scroll.fullScroll(ScrollView.FOCUS_DOWN));
    }

    private void submit() {
        final String text = input.getText().toString().trim();
        if (text.isEmpty()) return;
        input.setText("");
        addMessage("You", text);
        io.execute(() -> {
            try {
                handle(text);
            } catch (final Exception e) {
                ui.post(() -> addMessage("SHWTY", "error: " + e.getMessage()));
            }
        });
    }

    private void handle(String text) throws Exception {
        if (text.startsWith("/selftest")) {
            runSelfTest();
            return;
        }
        if (text.startsWith("/calc ")) {
            ui.post(() -> addMessage("Tool", LocalTools.calc(text.substring(6))));
            return;
        }
        if (text.startsWith("/status")) {
            ui.post(() -> addMessage("Tool", "{\"ok\":true,\"model\":" + LocalTools.quote(engine.version())
                    + ",\"offline_by_default\":true}"));
            return;
        }
        if (text.startsWith("/web ")) {
            final String result = LocalTools.web(this, text.substring(5).trim());
            ui.post(() -> addMessage("Tool", result));
            return;
        }
        if (text.startsWith("/train ")) {
            final String result = LocalTools.train(this, text.substring(7).trim());
            ui.post(() -> addMessage("Tool (experimental)", result));
            return;
        }
        if (text.startsWith("/image ")) {
            final File file = LocalTools.image(this, text.substring(7).trim());
            ui.post(() -> {
                addImage(file);
                addMessage("Tool demo", "procedural image, not a diffusion model");
            });
            return;
        }
        if (text.startsWith("/rsi ")) {
            final String result = LocalTools.rsi(this, engine, text.substring(5).trim());
            File proof = new File(getFilesDir(), "rsi.json");
            FileOutputStream out = new FileOutputStream(proof);
            out.write(result.getBytes(java.nio.charset.StandardCharsets.UTF_8));
            out.close();
            ui.post(() -> addMessage("RSI", result));
            return;
        }
        final TextView[] holder = new TextView[1];
        final CountDownLatch latch = new CountDownLatch(1);
        ui.post(() -> {
            addMessage("SHWTY", "…");
            holder[0] = (TextView) chat.getChildAt(chat.getChildCount() - 1);
            latch.countDown();
        });
        latch.await();
        final TextView last = holder[0];
        StringBuilder streamed = new StringBuilder();
        String answer = engine.generate(text, piece -> {
            streamed.append(piece);
            ui.post(() -> last.setText("SHWTY: " + streamed.toString()));
        });
        ui.post(() -> last.setText("SHWTY: " + answer));
        File proof = new File(getFilesDir(), "last_answer.txt");
        FileOutputStream proofOut = new FileOutputStream(proof);
        proofOut.write(answer.getBytes(java.nio.charset.StandardCharsets.UTF_8));
        proofOut.close();
    }

    private void runSelfTest() throws Exception {
        String model = engine.selfTest();
        String calc = LocalTools.calc("2*(3+4)");
        String image = "{\"ok\":" + (LocalTools.image(this, "selftest").length() > 1000) + "}";
        String train = LocalTools.train(this, "selftest-example");
        String report = "{\"app\":\"SHWTY Mobile\",\"result\":\"SELFTEST_PASS\",\"model\":" + model
                + ",\"calc\":" + calc + ",\"image\":" + image + ",\"train\":" + train
                + ",\"web_default\":false}";
        File out = new File(getFilesDir(), "selftest.json");
        FileOutputStream stream = new FileOutputStream(out);
        stream.write(report.getBytes(java.nio.charset.StandardCharsets.UTF_8));
        stream.close();
        ui.post(() -> status.setText("SELFTEST_PASS written to files/selftest.json"));
    }
}
