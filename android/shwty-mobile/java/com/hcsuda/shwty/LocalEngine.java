package com.hcsuda.shwty;

import android.content.Context;

import ai.onnxruntime.OnnxTensor;
import ai.onnxruntime.OrtEnvironment;
import ai.onnxruntime.OrtSession;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;

final class LocalEngine {
    interface TokenSink {
        void onToken(String text);
    }

    private static final int LAYERS = 30;
    private static final int HEADS = 3;
    private static final int HEAD_DIM = 64;
    private static final int MAX_CONTEXT = 384;
    private static final int MAX_NEW_TOKENS = 72;

    private final OrtEnvironment env = OrtEnvironment.getEnvironment();
    private final OrtSession session;
    private final BpeTokenizer tokenizer;
    private final int eosId;
    private final java.util.concurrent.atomic.AtomicBoolean cancelled =
            new java.util.concurrent.atomic.AtomicBoolean(false);
    private volatile String lastTiming = "";

    /** Human-readable, separately measured prefill/decode timing from the last generate(). */
    String lastTiming() {
        return lastTiming;
    }

    /** Request cancellation of the current generation; the loop stops at the next token. */
    void cancel() {
        cancelled.set(true);
    }

    LocalEngine(Context context) throws Exception {
        File dir = new File(context.getFilesDir(), "hcsuda-model");
        if (!dir.exists() && !dir.mkdirs()) throw new IllegalStateException("cannot create model directory");
        String[] assets = {"model_int8.onnx", "vocab.json", "merges.txt"};
        for (String asset : assets) {
            File target = new File(dir, asset);
            if (!target.exists()) copyAsset(context, "models/" + asset, target);
        }
        OrtSession.SessionOptions options = new OrtSession.SessionOptions();
        options.setIntraOpNumThreads(2);
        options.setInterOpNumThreads(1);
        options.setOptimizationLevel(OrtSession.SessionOptions.OptLevel.BASIC_OPT);
        options.setMemoryPatternOptimization(false);
        session = env.createSession(new File(dir, "model_int8.onnx").getAbsolutePath(), options);
        InputStream vocab = context.getAssets().open("models/vocab.json");
        InputStream merges = context.getAssets().open("models/merges.txt");
        tokenizer = new BpeTokenizer(vocab, merges);
        vocab.close();
        merges.close();
        eosId = tokenizer.idOf("<|im_end|>");
    }

    private static void copyAsset(Context context, String name, File target) throws Exception {
        InputStream in = context.getAssets().open(name);
        OutputStream out = new FileOutputStream(target);
        byte[] buffer = new byte[65536];
        int read;
        while ((read = in.read(buffer)) > 0) out.write(buffer, 0, read);
        out.close();
        in.close();
    }

    String version() {
        return "ort=" + env.getVersion() + " vocab=" + tokenizer.size();
    }

    String generate(String prompt, TokenSink sink) throws Exception {
        cancelled.set(false);
        long started = System.nanoTime();
        long prefillMs = 0;
        int generated = 0;
        String wrapped = "<|im_start|>system\nYou are SHWTY Mobile, a small local assistant. Answer briefly and accurately.\n"
                + "<|im_end|>\n<|im_start|>user\n" + prompt + "<|im_end|>\n<|im_start|>assistant\n";
        long[] promptTokens = tokenizer.encode(wrapped);
        if (promptTokens.length == 0 || promptTokens.length > MAX_CONTEXT - MAX_NEW_TOKENS) {
            throw new IllegalArgumentException("prompt too long");
        }
        List<Long> all = new ArrayList<Long>();
        for (long id : promptTokens) all.add(Long.valueOf(id));

        int pastLength = 1;
        int positionOffset = 1;
        float[][][][][] pastKeys = new float[LAYERS][][][][];
        float[][][][][] pastValues = new float[LAYERS][][][][];
        for (int i = 0; i < LAYERS; i++) {
            pastKeys[i] = new float[1][HEADS][pastLength][HEAD_DIM];
            pastValues[i] = new float[1][HEADS][pastLength][HEAD_DIM];
        }

        StringBuilder text = new StringBuilder();
        for (int step = 0; step < MAX_NEW_TOKENS; step++) {
            if (cancelled.get()) break;
            int contextLength = all.size();
            long[] ids = new long[(step == 0) ? contextLength : 1];
            long[] positions = new long[ids.length];
            if (step == 0) {
                for (int i = 0; i < contextLength; i++) {
                    ids[i] = all.get(i).longValue();
                    positions[i] = positionOffset + i;
                }
            } else {
                ids[0] = all.get(contextLength - 1).longValue();
                positions[0] = positionOffset;
            }
            long[] mask = new long[pastLength + ids.length];
            for (int i = 0; i < mask.length; i++) mask[i] = 1;

            Map<String, OnnxTensor> inputs = new HashMap<String, OnnxTensor>();
            List<OnnxTensor> tensors = new ArrayList<OnnxTensor>();
            inputs.put("input_ids", add(tensors, OnnxTensor.createTensor(env, new long[][]{ids})));
            inputs.put("attention_mask", add(tensors, OnnxTensor.createTensor(env, new long[][]{mask})));
            inputs.put("position_ids", add(tensors, OnnxTensor.createTensor(env, new long[][]{positions})));
            for (int i = 0; i < LAYERS; i++) {
                inputs.put("past_key_values." + i + ".key", add(tensors, OnnxTensor.createTensor(env, pastKeys[i])));
                inputs.put("past_key_values." + i + ".value", add(tensors, OnnxTensor.createTensor(env, pastValues[i])));
            }
            OrtSession.Result result = session.run(inputs);
            if (step == 0) prefillMs = (System.nanoTime() - started) / 1000000L;
            try {
                float[][][] logits = (float[][][]) result.get("logits").get().getValue();
                long next = argmax(logits[0][logits[0].length - 1]);
                if (next == eosId || next == 2) break;
                all.add(Long.valueOf(next));
                generated++;
                String piece = tokenizer.decode(new long[]{next});
                if (piece.length() > 0) {
                    text.append(piece);
                    if (sink != null) sink.onToken(piece);
                }
                float[][][][][] nextKeys = new float[LAYERS][][][][];
                float[][][][][] nextValues = new float[LAYERS][][][][];
                for (int i = 0; i < LAYERS; i++) {
                    nextKeys[i] = (float[][][][]) result.get("present." + i + ".key").get().getValue();
                    nextValues[i] = (float[][][][]) result.get("present." + i + ".value").get().getValue();
                }
                pastKeys = nextKeys;
                pastValues = nextValues;
                pastLength += ids.length;
                positionOffset += ids.length;
            } finally {
                result.close();
                for (OnnxTensor t : tensors) t.close();
            }
        }
        long totalMs = (System.nanoTime() - started) / 1000000L;
        long decodeMs = Math.max(1L, totalMs - prefillMs);
        double tokensPerSecond = generated * 1000.0 / decodeMs;
        lastTiming = String.format(Locale.ROOT,
                "prefill %d ms · decode %d ms · %.1f tok/s", prefillMs, decodeMs, tokensPerSecond);
        String answer = text.toString().trim();
        if (answer.isEmpty()) answer = "(no output from the local model)";
        return answer;
    }

    private static OnnxTensor add(List<OnnxTensor> list, OnnxTensor tensor) {
        list.add(tensor);
        return tensor;
    }

    private static long argmax(float[] values) {
        int best = 0;
        float max = Float.NEGATIVE_INFINITY;
        for (int i = 0; i < values.length; i++) {
            if (values[i] > max) {
                max = values[i];
                best = i;
            }
        }
        return (long) best;
    }

    String selfTest() throws Exception {
        final StringBuilder streamed = new StringBuilder();
        String answer = generate("Reply with exactly: PONG", new TokenSink() {
            @Override
            public void onToken(String text) {
                streamed.append(text);
            }
        });
        return String.format(Locale.ROOT,
                "{\"ok\":%s,\"answer_chars\":%d,\"streamed_chars\":%d,\"model\":\"%s\"}",
                answer.length() > 0 ? "true" : "false", answer.length(), streamed.length(), version());
    }
}
