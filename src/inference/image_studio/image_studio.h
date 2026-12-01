#pragma once

#include "hcsuda/hcsuda.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace hcs::image {

struct FitDimensions {
    uint32_t src_width = 0;
    uint32_t src_height = 0;
    uint32_t fit_width = 0;
    uint32_t fit_height = 0;
    float scale_factor = 1.0f;
};

struct LightroomGrade {
    float exposure = 0.0f;    /* EV offset [-2.0, +2.0] */
    float contrast = 1.0f;    /* multiplier [0.5, 2.0] */
    float saturation = 1.0f;  /* multiplier [0.0, 2.0] */
    float sharpen = 0.25f;    /* reserved for future detail processing */
};

struct ImageBuffer {
    uint32_t width = 0;
    uint32_t height = 0;
    std::vector<uint8_t> rgb; /* 3 bytes per pixel (R, G, B) */
};

/*
 * Auto-fits any input image dimensions to a Vulkan/Diffusion-friendly alignment
 * (e.g. multiple of 16) while approximating the source ratio and respecting max_dim.
 */
FitDimensions autoFitDimensions(uint32_t src_w, uint32_t src_h,
                                  uint32_t max_dim = 1024, uint32_t align = 16);

/* Bilinear 2x upscale and tone grading, bounded to 4096x4096 inputs. */
hcsResult upscale2xAndGrade(const ImageBuffer& src, const LightroomGrade& grade,
                            ImageBuffer* out);

/* Generates a deterministic synthetic test pattern and writes a valid 24-bit BMP. */
hcsResult writeBmp(const std::filesystem::path& path, const ImageBuffer& img);
hcsResult generateStudioProofBmp(const std::filesystem::path& before_bmp,
                                 const std::filesystem::path& after_2x_bmp);

} // namespace hcs::image
