package com.hcsuda.shwty;

import android.app.Activity;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.text.InputType;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import org.json.JSONObject;

import java.io.BufferedReader;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/**
 * SHWTY Mobile: a dependency-free LAN client for the HCSUDA Studio REST service.
 *
 * Flow: pair with the host using the 6-digit code shown by `hcsbridge-rest --lan`, then
 * query /api/v1/mobile/status and chat through /api/v1/agent/stream (SSE).
 * All work runs off the UI thread; the app never uploads anything to a remote service.
 */
public final class MainActivity extends Activity {

    private final ExecutorService io = Executors.newSingleThreadExecutor();
    private final Handler ui = new Handler(Looper.getMainLooper());

    private EditText hostField;
    private EditText portField;
    private EditText codeField;
    private EditText messageField;
    private TextView statusView;
    private TextView chatView;
    private LinearLayout rootView;

    private String token = "";

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(buildUi());
    }

    @Override
    protected void onDestroy() {
        io.shutdownNow();
        super.onDestroy();
    }

    private View buildUi() {
        LinearLayout root = new LinearLayout(this);
        rootView = root;
        root.setOrientation(LinearLayout.VERTICAL);
        int pad = (int) (16 * getResources().getDisplayMetrics().density);
        root.setPadding(pad, pad, pad, pad);

        hostField = field("Host", "192.168.1.10", InputType.TYPE_CLASS_TEXT);
        portField = field("Port", "8710", InputType.TYPE_CLASS_NUMBER);
        codeField = field("Pairing code", "000000", InputType.TYPE_CLASS_NUMBER);
        messageField = field("Message", "Who are you?", InputType.TYPE_CLASS_TEXT);

        Button pairButton = new Button(this);
        pairButton.setText("Pair with host");
        pairButton.setOnClickListener(v -> pair());

        Button discoverButton = new Button(this);
        discoverButton.setText("Discover host (LAN)");
        discoverButton.setOnClickListener(v -> discover());

        Button statusButton = new Button(this);
        statusButton.setText("Refresh status");
        statusButton.setOnClickListener(v -> status());

        Button sendButton = new Button(this);
        sendButton.setText("Send");
        sendButton.setOnClickListener(v -> chat());

        Button frameButton = new Button(this);
        frameButton.setText("Send screen frame");
        frameButton.setOnClickListener(v -> captureFrame());

        statusView = new TextView(this);
        statusView.setText("Not paired. Start the host with: hcsbridge-rest --lan");
        chatView = new TextView(this);
        chatView.setTextIsSelectable(true);

        ScrollView scroll = new ScrollView(this);
        scroll.addView(chatView);

        root.addView(hostField);
        root.addView(portField);
        root.addView(codeField);
        root.addView(pairButton);
        root.addView(discoverButton);
        root.addView(statusButton);
        root.addView(statusView);
        root.addView(messageField);
        root.addView(sendButton);
        root.addView(frameButton);
        root.addView(scroll, new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, 0, 1f));
        return root;
    }

    private EditText field(String hint, String initial, int type) {
        EditText edit = new EditText(this);
        edit.setHint(hint);
        edit.setText(initial);
        edit.setInputType(type);
        edit.setGravity(Gravity.START);
        return edit;
    }

    private String baseUrl() {
        return "http://" + hostField.getText().toString().trim() + ":"
                + portField.getText().toString().trim();
    }

    private void setStatus(final String text) {
        ui.post(() -> statusView.setText(text));
    }

    private void appendChat(final String text) {
        ui.post(() -> chatView.append(text));
    }

    private void pair() {
        final String url = baseUrl() + "/api/v1/mobile/pair";
        final String body = "{\"code\":\"" + codeField.getText().toString().trim() + "\"}";
        io.execute(() -> {
            try {
                HttpURLConnection connection = open("POST", url);
                write(connection, body);
                int code = connection.getResponseCode();
                String response = readAll(code < 400 ? connection.getInputStream()
                                                     : connection.getErrorStream());
                if (code == 200) {
                    token = new JSONObject(response).optString("token", "");
                    setStatus("Paired. Token stored in memory only.");
                } else {
                    setStatus("Pairing failed (HTTP " + code + "). Check the code.");
                }
                connection.disconnect();
            } catch (Exception exc) {
                setStatus("Pairing error: " + exc.getMessage());
            }
        });
    }

    private void status() {
        if (token.isEmpty()) {
            setStatus("Pair first.");
            return;
        }
        final String url = baseUrl() + "/api/v1/mobile/status";
        io.execute(() -> {
            try {
                HttpURLConnection connection = open("GET", url);
                connection.setRequestProperty("Authorization", "Bearer " + token);
                int code = connection.getResponseCode();
                String response = readAll(connection.getInputStream());
                setStatus("HTTP " + code + ": " + response);
                connection.disconnect();
            } catch (Exception exc) {
                setStatus("Status error: " + exc.getMessage());
            }
        });
    }

    private void chat() {
        if (token.isEmpty()) {
            setStatus("Pair first.");
            return;
        }
        final String url = baseUrl() + "/api/v1/agent/stream";
        final String prompt = messageField.getText().toString().trim();
        final String body = "{\"prompt\":" + JSONObject.quote(prompt) + ",\"lang\":\"en\"}";
        appendChat("\n> " + prompt + "\n");
        io.execute(() -> {
            HttpURLConnection connection = null;
            try {
                connection = open("POST", url);
                connection.setRequestProperty("Authorization", "Bearer " + token);
                write(connection, body);
                if (connection.getResponseCode() != 200) {
                    setStatus("Chat failed (HTTP " + connection.getResponseCode() + ")");
                    return;
                }
                BufferedReader reader = new BufferedReader(
                        new InputStreamReader(connection.getInputStream(), StandardCharsets.UTF_8));
                String line;
                while ((line = reader.readLine()) != null) {
                    if (line.startsWith("data: ")) {
                        try {
                            JSONObject data = new JSONObject(line.substring(6));
                            if (data.has("text")) {
                                appendChat(data.getString("text"));
                            }
                        } catch (Exception ignored) {
                            // Non-JSON data lines are ignored rather than crashing the stream.
                        }
                    }
                }
            } catch (Exception exc) {
                setStatus("Chat error: " + exc.getMessage());
            } finally {
                if (connection != null) {
                    connection.disconnect();
                }
            }
        });
    }

    /** Capture the current app view as a bounded PNG and POST it to /api/v1/mobile/vision. */
    private void captureFrame() {
        if (token.isEmpty()) {
            setStatus("Pair first.");
            return;
        }
        if (rootView == null || rootView.getWidth() == 0 || rootView.getHeight() == 0) {
            setStatus("Frame not ready yet.");
            return;
        }
        final int width = rootView.getWidth();
        final int height = rootView.getHeight();
        android.graphics.Bitmap full = android.graphics.Bitmap.createBitmap(
                width, height, android.graphics.Bitmap.Config.ARGB_8888);
        rootView.draw(new android.graphics.Canvas(full));
        final int maxDim = 360;
        final float scale = Math.min(1f, (float) maxDim / Math.max(width, height));
        android.graphics.Bitmap small = scale < 1f
                ? android.graphics.Bitmap.createScaledBitmap(full,
                        Math.max(1, (int) (width * scale)),
                        Math.max(1, (int) (height * scale)), true)
                : full;
        java.io.ByteArrayOutputStream buffer = new java.io.ByteArrayOutputStream();
        small.compress(android.graphics.Bitmap.CompressFormat.PNG, 100, buffer);
        final String encoded = android.util.Base64.encodeToString(
                buffer.toByteArray(), android.util.Base64.NO_WRAP);
        if (encoded.length() > 80000) {
            setStatus("Frame too large for the 64 KiB host limit; reduce on-screen detail.");
            return;
        }
        final String body = "{\"image_base64\":" + JSONObject.quote(encoded)
                + ",\"label\":\"android-screen\"}";
        io.execute(() -> {
            HttpURLConnection connection = null;
            try {
                connection = open("POST", baseUrl() + "/api/v1/mobile/vision");
                connection.setRequestProperty("Authorization", "Bearer " + token);
                write(connection, body);
                final int code = connection.getResponseCode();
                final String response = readAll(code < 400 ? connection.getInputStream()
                                                           : connection.getErrorStream());
                setStatus("Vision HTTP " + code + ": " + response);
            } catch (Exception exc) {
                setStatus("Vision error: " + exc.getMessage());
            } finally {
                if (connection != null) {
                    connection.disconnect();
                }
            }
        });
    }

    /** Broadcast the discovery magic and fill in host/port when a LAN host answers. */
    private void discover() {
        setStatus("Searching the LAN...");
        io.execute(() -> {
            final int discoveryPort = 8711;
            try (java.net.DatagramSocket socket = new java.net.DatagramSocket()) {
                socket.setBroadcast(true);
                socket.setSoTimeout(2000);
                byte[] probe = "HCSUDA-DISCOVER".getBytes(StandardCharsets.UTF_8);
                socket.send(new java.net.DatagramPacket(probe, probe.length,
                        java.net.InetAddress.getByName("255.255.255.255"), discoveryPort));
                byte[] buffer = new byte[256];
                java.net.DatagramPacket reply = new java.net.DatagramPacket(buffer, buffer.length);
                socket.receive(reply);
                JSONObject payload = new JSONObject(
                        new String(buffer, 0, reply.getLength(), StandardCharsets.UTF_8));
                final int port = payload.optInt("http_port", 0);
                final String host = reply.getAddress().getHostAddress();
                ui.post(() -> {
                    hostField.setText(host);
                    if (port > 0) {
                        portField.setText(String.valueOf(port));
                    }
                });
                setStatus("Found host " + host + ":" + port);
            } catch (Exception exc) {
                setStatus("Discovery failed; enter the host manually: " + exc.getMessage());
            }
        });
    }

    private HttpURLConnection open(String method, String url) throws Exception {
        HttpURLConnection connection = (HttpURLConnection) new URL(url).openConnection();
        connection.setRequestMethod(method);
        connection.setConnectTimeout(5000);
        connection.setReadTimeout(120000);
        connection.setRequestProperty("Content-Type", "application/json");
        if ("POST".equals(method)) {
            connection.setDoOutput(true);
        }
        return connection;
    }

    private static void write(HttpURLConnection connection, String body) throws Exception {
        byte[] bytes = body.getBytes(StandardCharsets.UTF_8);
        connection.setFixedLengthStreamingMode(bytes.length);
        try (OutputStream out = connection.getOutputStream()) {
            out.write(bytes);
        }
    }

    private static String readAll(InputStream stream) throws Exception {
        if (stream == null) {
            return "";
        }
        StringBuilder builder = new StringBuilder();
        try (BufferedReader reader = new BufferedReader(
                new InputStreamReader(stream, StandardCharsets.UTF_8))) {
            String line;
            while ((line = reader.readLine()) != null) {
                builder.append(line).append('\n');
            }
        }
        return builder.toString();
    }
}
