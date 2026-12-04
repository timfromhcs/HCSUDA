package com.hcsuda.shwty;

import android.util.JsonReader;

import java.io.BufferedReader;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.StringReader;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

final class BpeTokenizer {
    private static final Pattern CHUNKS = Pattern.compile("<\\|[a-z_]+\\|>|[A-Za-z]+|[0-9]+|[^\\sA-Za-z0-9]+|\\s+");
    private final Map<String, Integer> vocab = new HashMap<String, Integer>();
    private final Map<Integer, String> ids = new HashMap<Integer, String>();
    private final Map<String, Integer> ranks = new HashMap<String, Integer>();
    private final Map<Integer, String> byteDecoder = new HashMap<Integer, String>();

    BpeTokenizer(InputStream vocabJson, InputStream mergesTxt) throws Exception {
        JsonReader reader = new JsonReader(new InputStreamReader(vocabJson, StandardCharsets.UTF_8));
        reader.beginObject();
        while (reader.hasNext()) {
            String token = reader.nextName();
            int id = reader.nextInt();
            vocab.put(token, Integer.valueOf(id));
            ids.put(Integer.valueOf(id), token);
        }
        reader.endObject();
        reader.close();

        BufferedReader merges = new BufferedReader(new InputStreamReader(mergesTxt, StandardCharsets.UTF_8));
        String line;
        int rank = 0;
        while ((line = merges.readLine()) != null) {
            if (line.isEmpty() || line.startsWith("#version")) continue;
            String[] parts = line.split(" ");
            if (parts.length == 2) ranks.put(parts[0] + "\u0000" + parts[1], Integer.valueOf(rank++));
        }
        merges.close();
        buildByteMaps();
    }

    private void buildByteMaps() {
        List<Integer> bytes = new ArrayList<Integer>();
        for (int b = 33; b <= 126; b++) bytes.add(Integer.valueOf(b));
        for (int b = 161; b <= 172; b++) bytes.add(Integer.valueOf(b));
        for (int b = 174; b <= 255; b++) bytes.add(Integer.valueOf(b));
        List<Integer> cs = new ArrayList<Integer>(bytes);
        int n = 0;
        for (int b = 0; b < 256; b++) {
            if (!bytes.contains(Integer.valueOf(b))) {
                bytes.add(Integer.valueOf(b));
                cs.add(Integer.valueOf(256 + n++));
            }
        }
        for (int i = 0; i < bytes.size(); i++) {
            byteDecoder.put(bytes.get(i), String.valueOf((char) cs.get(i).intValue()));
        }
    }

    int idOf(String token) {
        Integer id = vocab.get(token);
        return id == null ? 0 : id.intValue();
    }

    int size() {
        return vocab.size();
    }

    private String unicode(String text) {
        StringBuilder out = new StringBuilder();
        byte[] raw = text.getBytes(StandardCharsets.UTF_8);
        for (byte b : raw) {
            String mapped = byteDecoder.get(Integer.valueOf(b & 0xff));
            out.append(mapped == null ? "?" : mapped);
        }
        return out.toString();
    }

    private List<String> bpe(String piece) {
        List<String> word = new ArrayList<String>();
        String mapped = unicode(piece);
        for (int i = 0; i < mapped.length(); i++) word.add(String.valueOf(mapped.charAt(i)));
        while (word.size() > 1) {
            int bestRank = Integer.MAX_VALUE;
            int bestIndex = -1;
            for (int i = 0; i + 1 < word.size(); i++) {
                Integer r = ranks.get(word.get(i) + "\u0000" + word.get(i + 1));
                if (r != null && r.intValue() < bestRank) {
                    bestRank = r.intValue();
                    bestIndex = i;
                }
            }
            if (bestIndex < 0) break;
            word.set(bestIndex, word.get(bestIndex) + word.get(bestIndex + 1));
            word.remove(bestIndex + 1);
        }
        return word;
    }

    long[] encode(String text) {
        List<Long> out = new ArrayList<Long>();
        Matcher matcher = CHUNKS.matcher(text);
        while (matcher.find()) {
            String piece = matcher.group();
            if (piece.startsWith("<|") && piece.endsWith("|>")) {
                out.add(Long.valueOf(idOf(piece)));
                continue;
            }
            for (String token : bpe(piece)) {
                Integer id = vocab.get(token);
                out.add(Long.valueOf(id == null ? 0 : id.intValue()));
            }
        }
        long[] result = new long[out.size()];
        for (int i = 0; i < result.length; i++) result[i] = out.get(i).longValue();
        return result;
    }

    String decode(long[] tokens) {
        StringBuilder mapped = new StringBuilder();
        for (long id : tokens) {
            String token = ids.get(Integer.valueOf((int) id));
            if (token == null || token.startsWith("<|")) continue;
            mapped.append(token);
        }
        byte[] bytes = new byte[mapped.length()];
        Map<String, Integer> reverse = new HashMap<String, Integer>();
        for (Map.Entry<Integer, String> entry : byteDecoder.entrySet()) {
            reverse.put(entry.getValue(), entry.getKey());
        }
        for (int i = 0; i < mapped.length(); i++) {
            Integer b = reverse.get(String.valueOf(mapped.charAt(i)));
            bytes[i] = b == null ? (byte) 63 : (byte) b.intValue();
        }
        return new String(bytes, StandardCharsets.UTF_8);
    }
}
