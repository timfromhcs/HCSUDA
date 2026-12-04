package com.hcsuda.shwty;

import android.content.Context;
import android.graphics.drawable.GradientDrawable;

/**
 * Small dependency-free drawing helpers for the SHWTY Mobile chat theme.
 * No AndroidX/Material so the headless aapt2 + javac (Java 8) build stays intact.
 */
final class UiKit {
    // Palette mirrors the HCS Studio dark tokens (see src/api/rest/studio/studio.css).
    static final int BG = 0xFF0B0F18;
    static final int SURFACE = 0xFF111A2B;
    static final int SURFACE_2 = 0xFF16223A;
    static final int OUTLINE = 0xFF243250;
    static final int TEXT = 0xFFE8F1FF;
    static final int MUTED = 0xFF8FA3BD;
    static final int ACCENT = 0xFF14E6D0;
    static final int ACCENT_INK = 0xFF04121A;
    static final int USER_BG = 0xFF12314A;
    static final int BOT_BG = 0xFF141D30;
    static final int TOOL_BG = 0xFF0E1626;
    static final int OK = 0xFF34D399;
    static final int WARN = 0xFFFBBF24;

    private UiKit() { }

    static int dp(Context context, float value) {
        return Math.round(value * context.getResources().getDisplayMetrics().density);
    }

    static GradientDrawable rounded(int fill, float radiusPx) {
        return rounded(fill, radiusPx, 0, 0);
    }

    static GradientDrawable rounded(int fill, float radiusPx, int strokeWidthPx, int strokeColor) {
        GradientDrawable shape = new GradientDrawable();
        shape.setShape(GradientDrawable.RECTANGLE);
        shape.setColor(fill);
        shape.setCornerRadius(radiusPx);
        if (strokeWidthPx > 0) shape.setStroke(strokeWidthPx, strokeColor);
        return shape;
    }

    /** Chat bubble with a squared-off corner acting as the sender "tail". */
    static GradientDrawable bubble(int fill, float radiusPx, boolean tailRight) {
        GradientDrawable shape = new GradientDrawable();
        shape.setShape(GradientDrawable.RECTANGLE);
        shape.setColor(fill);
        float tail = radiusPx * 0.34f;
        float[] radii = tailRight
                ? new float[]{radiusPx, radiusPx, radiusPx, radiusPx, tail, tail, radiusPx, radiusPx}
                : new float[]{radiusPx, radiusPx, radiusPx, radiusPx, radiusPx, radiusPx, tail, tail};
        shape.setCornerRadii(radii);
        return shape;
    }
}
