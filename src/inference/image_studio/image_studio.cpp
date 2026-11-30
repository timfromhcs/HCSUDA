#include "inference/image_studio/image_studio.h"

#include "core/internal.h"

#include <algorithm>
#include <cmath>
#include <fstream>

namespace hcs::image {

namespace {

uint8_t clampU8(float v)
{
    if (v <= 0.0f) return 0;
    if (v >= 255.0f) return 255;
    return static_cast<uint8_t>(std::lround(v));
}

void sampleBilinear(const ImageBuffer& src, float u, float v, float out_rgb[3])
{
    const float fx = std::clamp(u, 0.0f, static_cast<float>(src.width - 1));
    const float fy = std::clamp(v, 0.0f, static_cast<float>(src.height - 1));
    const uint32_t x0 = static_cast<uint32_t>(fx);
    const uint32_t y0 = static_cast<uint32_t>(fy);
    const uint32_t x1 = std::min(x0 + 1, src.width - 1);
    const uint32_t y1 = std::min(y0 + 1, src.height - 1);
    const float tx = fx - static_cast<float>(x0);
    const float ty = fy - static_cast<float>(y0);

    for (int c = 0; c < 3; ++c) {
        const float p00 = src.rgb[(size_t(y0) * src.width + x0) * 3 + c];
        const float p10 = src.rgb[(size_t(y0) * src.width + x1) * 3 + c];
        const float p01 = src.rgb[(size_t(y1) * src.width + x0) * 3 + c];
        const float p11 = src.rgb[(size_t(y1) * src.width + x1) * 3 + c];
        const float top = p00 + (p10 - p00) * tx;
        const float bot = p01 + (p11 - p01) * tx;
        out_rgb[c] = top + (bot - top) * ty;
    }
}

} // namespace

FitDimensions autoFitDimensions(uint32_t src_w, uint32_t src_h,
                                  uint32_t max_dim, uint32_t align)
{
    FitDimensions fd;
    fd.src_width = src_w;
    fd.src_height = src_h;
    if (src_w == 0 || src_h == 0 || max_dim == 0 || align == 0) {
        return fd;
    }
    const uint32_t longer = std::max(src_w, src_h);
    const float scale = (longer > max_dim)
                            ? (static_cast<float>(max_dim) / static_cast<float>(longer))
                            : 1.0f;
    auto snap = [&](uint32_t v) -> uint32_t {
        const uint32_t scaled = static_cast<uint32_t>(std::lround(static_cast<float>(v) * scale));
        const uint32_t aligned = ((scaled + align / 2) / align) * align;
        return std::clamp(aligned, align, max_dim);
    };
    fd.fit_width = snap(src_w);
    fd.fit_height = snap(src_h);
    fd.scale_factor = scale;
    return fd;
}

hcsResult upscale2xAndGrade(const ImageBuffer& src, const LightroomGrade& grade,
                            ImageBuffer* out)
{
    if (!out || src.width == 0 || src.height == 0 ||
        src.rgb.size() != size_t(src.width) * src.height * 3) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "upscale2xAndGrade", "invalid source image");
    }
    if (src.width > 4096 || src.height > 4096) {
        return hcs::fail(HCS_E_OUT_OF_MEMORY, "upscale2xAndGrade", "image exceeds 4K safety cap");
    }

    const uint32_t ow = src.width * 2;
    const uint32_t oh = src.height * 2;
    out->width = ow;
    out->height = oh;
    out->rgb.resize(size_t(ow) * oh * 3);

    const float exp_mul = std::pow(2.0f, std::clamp(grade.exposure, -2.0f, 2.0f));
    const float contrast = std::clamp(grade.contrast, 0.5f, 2.0f);
    const float sat = std::clamp(grade.saturation, 0.0f, 2.0f);

    for (uint32_t y = 0; y < oh; ++y) {
        const float fy = (static_cast<float>(y) + 0.5f) * 0.5f - 0.5f;
        for (uint32_t x = 0; x < ow; ++x) {
            const float fx = (static_cast<float>(x) + 0.5f) * 0.5f - 0.5f;
            float rgb[3]{};
            sampleBilinear(src, fx, fy, rgb);

            for (int c = 0; c < 3; ++c) {
                float v = rgb[c] * exp_mul;
                v = (v - 127.5f) * contrast + 127.5f;
                rgb[c] = v;
            }
            const float luma = 0.299f * rgb[0] + 0.587f * rgb[1] + 0.114f * rgb[2];
            for (int c = 0; c < 3; ++c) {
                rgb[c] = luma + (rgb[c] - luma) * sat;
                out->rgb[(size_t(y) * ow + x) * 3 + c] = clampU8(rgb[c]);
            }
        }
    }
    return HCS_SUCCESS;
}

hcsResult writeBmp(const std::filesystem::path& path, const ImageBuffer& img)
{
    if (img.width == 0 || img.height == 0 ||
        img.rgb.size() != size_t(img.width) * img.height * 3) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "writeBmp", "invalid image buffer");
    }
    const uint32_t row_bytes = img.width * 3;
    const uint32_t pad = (4 - (row_bytes % 4)) % 4;
    const uint32_t stride = row_bytes + pad;
    const uint32_t pixel_bytes = stride * img.height;
    const uint32_t file_bytes = 54 + pixel_bytes;

    uint8_t hdr[54]{};
    hdr[0] = 'B'; hdr[1] = 'M';
    hdr[2] = file_bytes & 0xFF; hdr[3] = (file_bytes >> 8) & 0xFF;
    hdr[4] = (file_bytes >> 16) & 0xFF; hdr[5] = (file_bytes >> 24) & 0xFF;
    hdr[10] = 54;
    hdr[14] = 40;
    hdr[18] = img.width & 0xFF; hdr[19] = (img.width >> 8) & 0xFF;
    hdr[22] = img.height & 0xFF; hdr[23] = (img.height >> 8) & 0xFF;
    hdr[26] = 1;
    hdr[28] = 24;

    std::ofstream os(path, std::ios::binary);
    if (!os.is_open()) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "writeBmp", "cannot open output path");
    }
    os.write(reinterpret_cast<const char*>(hdr), 54);
    std::vector<uint8_t> row(stride, 0);
    for (int32_t y = static_cast<int32_t>(img.height) - 1; y >= 0; --y) {
        for (uint32_t x = 0; x < img.width; ++x) {
            const size_t s = (size_t(y) * img.width + x) * 3;
            row[x * 3 + 0] = img.rgb[s + 2]; /* BGR */
            row[x * 3 + 1] = img.rgb[s + 1];
            row[x * 3 + 2] = img.rgb[s + 0];
        }
        os.write(reinterpret_cast<const char*>(row.data()), static_cast<std::streamsize>(stride));
    }
    return HCS_SUCCESS;
}

hcsResult generateStudioProofBmp(const std::filesystem::path& before_bmp,
                                 const std::filesystem::path& after_2x_bmp)
{
    ImageBuffer src;
    src.width = 256;
    src.height = 160;
    src.rgb.resize(size_t(src.width) * src.height * 3);
    for (uint32_t y = 0; y < src.height; ++y) {
        for (uint32_t x = 0; x < src.width; ++x) {
            const float u = static_cast<float>(x) / static_cast<float>(src.width);
            const float v = static_cast<float>(y) / static_cast<float>(src.height);
            const float ring = 0.5f + 0.5f * std::sin(u * 18.0f) * std::cos(v * 14.0f);
            src.rgb[(size_t(y) * src.width + x) * 3 + 0] = clampU8(25.0f + 160.0f * u * ring);
            src.rgb[(size_t(y) * src.width + x) * 3 + 1] = clampU8(60.0f + 170.0f * (1.0f - v) * ring);
            src.rgb[(size_t(y) * src.width + x) * 3 + 2] = clampU8(110.0f + 135.0f * v);
        }
    }
    const hcsResult r1 = writeBmp(before_bmp, src);
    if (r1 != HCS_SUCCESS) return r1;

    ImageBuffer upscaled;
    LightroomGrade grade;
    grade.exposure = 0.25f;
    grade.contrast = 1.18f;
    grade.saturation = 1.20f;
    const hcsResult r2 = upscale2xAndGrade(src, grade, &upscaled);
    if (r2 != HCS_SUCCESS) return r2;
    return writeBmp(after_2x_bmp, upscaled);
}

} // namespace hcs::image
