package com.hcsuda.shwty;

import android.Manifest;
import android.app.Activity;
import android.content.pm.PackageManager;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.media.AudioFormat;
import android.media.AudioRecord;
import android.media.MediaRecorder;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.text.InputType;
import android.util.Base64;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import org.json.JSONObject;

import java.io.BufferedReader;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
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

    private static final int MAX_HTTP_BODY_BYTES = 65536;
    private static final int REQ_RECORD_AUDIO = 1001;
    private static final int VOICE_SAMPLE_RATE = 16000;
    private static final int MAX_PCM_BYTES = 44000;
    private static final int MIN_PCM_BYTES = 1600;

    private final ExecutorService io = Executors.newSingleThreadExecutor();
    private final Handler ui = new Handler(Looper.getMainLooper());
    private final Object voiceLock = new Object();

    private EditText hostField;
    private EditText portField;
    private EditText codeField;
    private EditText messageField;
    private TextView statusView;
    private TextView chatView;
    private Button voiceButton;
    private LinearLayout rootView;

    private String token = "";
    private volatile boolean recording = false;
    private volatile boolean destroyed = false;
    private AudioRecord activeRecorder = null;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(buildUi());
    }

    @Override
    protected void onDestroy() {
        destroyed = true;
        recording = false;
        synchronized (voiceLock) {
            if (activeRecorder != null) {
                try {
                    activeRecorder.stop();
                } catch (IllegalStateException ignored) {
                }
                activeRecorder.release();
                activeRecorder = null;
            }
        }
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

        voiceButton = new Button(this);
        voiceButton.setText("Start Voice");
        voiceButton.setOnClickListener(v -> toggleVoice());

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
        root.addView(voiceButton);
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

    /** Capture the current app view bounded strictly to <= 64 KiB JSON and POST to /api/v1/mobile/vision. */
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
        final Bitmap full = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888);
        rootView.draw(new Canvas(full));
        setStatus("Compressing screen frame...");
        io.execute(() -> {
            HttpURLConnection connection = null;
            try {
                final int[] dims = new int[]{360, 360, 360, 280, 200};
                final Bitmap.CompressFormat[] formats = new Bitmap.CompressFormat[]{
                        Bitmap.CompressFormat.PNG,
                        Bitmap.CompressFormat.JPEG,
                        Bitmap.CompressFormat.JPEG,
                        Bitmap.CompressFormat.JPEG,
                        Bitmap.CompressFormat.JPEG
                };
                final int[] qualities = new int[]{100, 80, 60, 60, 45};

                String fittedBody = null;
                int fittedBytes = 0;
                for (int i = 0; i < dims.length; i++) {
                    final float scale = Math.min(1f, (float) dims[i] / Math.max(width, height));
                    final Bitmap candidate = scale < 1f
                            ? Bitmap.createScaledBitmap(full,
                                    Math.max(1, (int) (width * scale)),
                                    Math.max(1, (int) (height * scale)), true)
                            : full;
                    final ByteArrayOutputStream buffer = new ByteArrayOutputStream();
                    try {
                        candidate.compress(formats[i], qualities[i], buffer);
                    } finally {
                        if (candidate != full) {
                            candidate.recycle();
                        }
                    }
                    final String encoded = Base64.encodeToString(
                            buffer.toByteArray(), Base64.NO_WRAP);
                    final String body = "{\"image_base64\":" + JSONObject.quote(encoded)
                            + ",\"label\":\"android-screen\"}";
                    final int byteLen = body.getBytes(StandardCharsets.UTF_8).length;
                    if (byteLen <= MAX_HTTP_BODY_BYTES) {
                        fittedBody = body;
                        fittedBytes = byteLen;
                        break;
                    }
                }
                if (fittedBody == null) {
                    setStatus("Frame too large for the 64 KiB host limit even after JPEG downscale.");
                    return;
                }
                connection = open("POST", baseUrl() + "/api/v1/mobile/vision");
                connection.setRequestProperty("Authorization", "Bearer " + token);
                write(connection, fittedBody);
                final int code = connection.getResponseCode();
                final String response = readAll(code < 400 ? connection.getInputStream()
                                                           : connection.getErrorStream());
                setStatus("Vision HTTP " + code + " (" + fittedBytes + " B): " + response);
            } catch (Exception exc) {
                setStatus("Vision error: " + exc.getMessage());
            } finally {
                full.recycle();
                if (connection != null) {
                    connection.disconnect();
                }
            }
        });
    }

    /** Push-to-Talk voice toggle: record 16 kHz mono PCM16 WAV (<= 44 KB PCM) and POST /api/v1/mobile/voice. */
    private void toggleVoice() {
        if (token.isEmpty()) {
            setStatus("Pair first.");
            return;
        }
        if (recording) {
            stopVoiceRecording();
            return;
        }
        if (checkSelfPermission(Manifest.permission.RECORD_AUDIO) != PackageManager.PERMISSION_GRANTED) {
            setStatus("Requesting microphone permission...");
            requestPermissions(new String[]{Manifest.permission.RECORD_AUDIO}, REQ_RECORD_AUDIO);
            return;
        }
        startVoiceRecording();
    }

    @Override
    public void onRequestPermissionsResult(int requestCode, String[] permissions, int[] grantResults) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults);
        if (requestCode == REQ_RECORD_AUDIO) {
            if (grantResults.length > 0 && grantResults[0] == PackageManager.PERMISSION_GRANTED) {
                startVoiceRecording();
            } else {
                setStatus("Microphone permission denied; Push-to-Talk unavailable.");
            }
        }
    }

    private void stopVoiceRecording() {
        recording = false;
        synchronized (voiceLock) {
            if (activeRecorder != null) {
                try {
                    activeRecorder.stop();
                } catch (IllegalStateException ignored) {
                }
            }
        }
    }

    private void startVoiceRecording() {
        final int minBuf = AudioRecord.getMinBufferSize(
                VOICE_SAMPLE_RATE, AudioFormat.CHANNEL_IN_MONO, AudioFormat.ENCODING_PCM_16BIT);
        if (minBuf <= 0) {
            setStatus("AudioRecord unsupported on this device (minBuffer=" + minBuf + ").");
            return;
        }
        final int bufferBytes = Math.max(minBuf * 2, 4096);
        final AudioRecord recorder;
        try {
            recorder = new AudioRecord(
                    MediaRecorder.AudioSource.MIC,
                    VOICE_SAMPLE_RATE,
                    AudioFormat.CHANNEL_IN_MONO,
                    AudioFormat.ENCODING_PCM_16BIT,
                    bufferBytes);
        } catch (SecurityException sec) {
            setStatus("Microphone permission required: " + sec.getMessage());
            return;
        }
        if (recorder.getState() != AudioRecord.STATE_INITIALIZED) {
            recorder.release();
            setStatus("Microphone failed to initialize.");
            return;
        }
        synchronized (voiceLock) {
            if (recording || destroyed) {
                recorder.release();
                return;
            }
            activeRecorder = recorder;
            recording = true;
        }
        ui.post(() -> voiceButton.setText("Stop & Send Voice"));
        setStatus("Recording voice (16 kHz mono, max 1.37s)...");

        new Thread(() -> {
            final ByteArrayOutputStream pcm = new ByteArrayOutputStream(MAX_PCM_BYTES);
            try {
                recorder.startRecording();
                final byte[] chunk = new byte[2048];
                while (recording && !destroyed && pcm.size() < MAX_PCM_BYTES) {
                    final int maxRead = Math.min(chunk.length, MAX_PCM_BYTES - pcm.size());
                    final int n = recorder.read(chunk, 0, maxRead);
                    if (n > 0) {
                        pcm.write(chunk, 0, n);
                    } else if (n < 0) {
                        break;
                    }
                }
            } catch (Exception exc) {
                setStatus("Voice capture error: " + exc.getMessage());
            } finally {
                recording = false;
                synchronized (voiceLock) {
                    if (activeRecorder == recorder) {
                        activeRecorder = null;
                    }
                    try {
                        recorder.stop();
                    } catch (IllegalStateException ignored) {
                    }
                    recorder.release();
                }
                if (!destroyed) {
                    ui.post(() -> voiceButton.setText("Start Voice"));
                }
            }

            if (destroyed) {
                return;
            }
            final byte[] pcmBytes = pcm.toByteArray();
            if (pcmBytes.length < MIN_PCM_BYTES) {
                setStatus("Voice capture too short (" + pcmBytes.length + " B); tap Start Voice and speak.");
                return;
            }
            final byte[] wavBytes = buildWavPcm16Mono(pcmBytes, VOICE_SAMPLE_RATE);
            final String encoded = Base64.encodeToString(wavBytes, Base64.NO_WRAP);
            final String body = "{\"audio_wav_base64\":" + JSONObject.quote(encoded)
                    + ",\"language\":\"en\"}";
            final int bodyLen = body.getBytes(StandardCharsets.UTF_8).length;
            if (bodyLen > MAX_HTTP_BODY_BYTES) {
                setStatus("Voice payload (" + bodyLen + " B) exceeds 64 KiB host limit.");
                return;
            }

            setStatus("Uploading voice (" + wavBytes.length + " B WAV)...");
            io.execute(() -> {
                HttpURLConnection connection = null;
                try {
                    connection = open("POST", baseUrl() + "/api/v1/mobile/voice");
                    connection.setRequestProperty("Authorization", "Bearer " + token);
                    write(connection, body);
                    final int code = connection.getResponseCode();
                    final String response = readAll(code < 400 ? connection.getInputStream()
                                                               : connection.getErrorStream());
                    if (code == 200) {
                        final JSONObject json = new JSONObject(response);
                        final String transcript = json.optString(
                                "text", json.optString("transcript", "")).trim();
                        if (!transcript.isEmpty()) {
                            setStatus("Voice HTTP 200: " + transcript);
                            ui.post(() -> {
                                messageField.setText(transcript);
                                chat();
                            });
                        } else {
                            setStatus("Voice HTTP 200 (empty transcript)");
                        }
                    } else {
                        setStatus("Voice HTTP " + code + ": " + response);
                    }
                } catch (Exception exc) {
                    setStatus("Voice upload error: " + exc.getMessage());
                } finally {
                    if (connection != null) {
                        connection.disconnect();
                    }
                }
            });
        }, "shwty-voice").start();
    }

    private static byte[] buildWavPcm16Mono(byte[] pcmBytes, int sampleRate) {
        final int dataLen = pcmBytes.length;
        final ByteBuffer header = ByteBuffer.allocate(44).order(ByteOrder.LITTLE_ENDIAN);
        header.put(new byte[]{'R', 'I', 'F', 'F'});
        header.putInt(36 + dataLen);
        header.put(new byte[]{'W', 'A', 'V', 'E'});
        header.put(new byte[]{'f', 'm', 't', ' '});
        header.putInt(16); // PCM fmt subchunk size
        header.putShort((short) 1); // PCM format
        header.putShort((short) 1); // mono
        header.putInt(sampleRate);
        header.putInt(sampleRate * 2); // byte rate = sampleRate * channels * bits/8
        header.putShort((short) 2); // block align
        header.putShort((short) 16); // bits per sample
        header.put(new byte[]{'d', 'a', 't', 'a'});
        header.putInt(dataLen);

        final byte[] wav = new byte[44 + dataLen];
        System.arraycopy(header.array(), 0, wav, 0, 44);
        System.arraycopy(pcmBytes, 0, wav, 44, dataLen);
        return wav;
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
