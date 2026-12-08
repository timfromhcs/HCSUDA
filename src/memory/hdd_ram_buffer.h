#pragma once

#include "hcsuda/hcsuda.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <vector>

namespace hcs::memory {

constexpr size_t kQuantBlockSize = 32;
constexpr size_t kQ8_0BlockBytes = 2 + 32;  /* fp16 scale + 32 x int8 */
constexpr size_t kQ4_0BlockBytes = 2 + 16;  /* fp16 scale + 16 x packed uint8 nibbles */

enum class QuantFormat {
    F32 = 0,
    F16 = 1,
    Q8_0 = 2,
    Q4_0 = 3
};

const char* quantFormatName(QuantFormat fmt);
bool parseQuantFormat(const std::string& s, QuantFormat* out);

/* Overflow-safe byte-size calculation for a given element count and format. */
hcsResult quantizedByteSize(QuantFormat fmt, size_t element_count, size_t* out_bytes);

/* IEEE-754 half-precision helpers. */
uint16_t f32ToF16(float value);
float f16ToF32(uint16_t bits);

/* Live CPU quantize / dequantize kernels (bounds-safe for any element_count). */
hcsResult quantizeF32ToF16(const float* src, uint16_t* dst, size_t element_count);
hcsResult dequantizeF16ToF32(const uint16_t* src, float* dst, size_t element_count);

hcsResult quantizeF32ToQ8_0(const float* src, uint8_t* dst, size_t element_count);
hcsResult dequantizeQ8_0ToF32(const uint8_t* src, float* dst, size_t element_count);

hcsResult quantizeF32ToQ4_0(const float* src, uint8_t* dst, size_t element_count);
hcsResult dequantizeQ4_0ToF32(const uint8_t* src, float* dst, size_t element_count);

/* Q6_K dequantize (ggml layout, 210-byte blocks of 256 elements):
 * ql[128] lower 4 bits, qh[32] upper 2 bits, int8 scales[16], fp16 d.
 * y[j] = d * scales[j/16-adjusted] * ((6-bit quant) - 32); reference:
 * ggml.c dequantize_row_q6_K (ggml-org/llama.cpp, MIT). element_count must be
 * a multiple of 256; other sizes fail closed. */
hcsResult dequantizeQ6_KToF32(const uint8_t* src, float* dst, size_t element_count);

struct HddRamConfig {
    uint64_t ram_budget_bytes = 0;  /* 0 = auto conservative fraction of hostAvailableMemory */
    uint64_t chunk_bytes = 4ull << 20;
};

struct HddRamStats {
    uint64_t file_size_bytes = 0;
    uint64_t ram_budget_bytes = 0;
    uint64_t current_ram_bytes = 0;
    uint64_t peak_ram_bytes = 0;
    uint64_t hdd_bytes_read = 0;
    uint64_t elements_quantized = 0;
    uint64_t elements_dequantized = 0;
    uint64_t chunks_processed = 0;
};

/*
 * Memory-safe, UMA-aware HDD -> RAM streaming buffer with live quantize/dequantize
 * and optional bounded Vulkan/CPU hcsBuffer staging.
 */
class HddRamStreamBuffer {
public:
    explicit HddRamStreamBuffer(const HddRamConfig& cfg = {});
    ~HddRamStreamBuffer();

    HddRamStreamBuffer(const HddRamStreamBuffer&) = delete;
    HddRamStreamBuffer& operator=(const HddRamStreamBuffer&) = delete;

    hcsResult open(const std::filesystem::path& file_path);
    void close();

    /* Reads a bounded raw chunk from HDD into `out_raw`, enforcing ram_budget_bytes. */
    hcsResult readChunk(uint64_t file_offset, uint64_t byte_len, std::vector<uint8_t>* out_raw);

    /* Streams a quantized chunk from HDD into bounded RAM and live-dequantizes to F32. */
    hcsResult streamAndDequantizeChunk(uint64_t file_offset,
                                        size_t element_count,
                                        QuantFormat src_fmt,
                                        std::vector<float>* out_f32);

    /* Live-quantizes F32 weights in bounded RAM and optionally uploads to an hcsBuffer. */
    hcsResult liveQuantizeAndStage(const float* src_f32,
                                   size_t element_count,
                                   QuantFormat dst_fmt,
                                   std::vector<uint8_t>* out_quantized,
                                   hcsContext ctx = nullptr,
                                   hcsBuffer* out_gpu_buf = nullptr);

    /* Releases internal scratch memory under UMA/RAM pressure. */
    void evictAll();

    HddRamStats stats() const;
    bool isOpen() const;

private:
    hcsResult reserveRam(uint64_t bytes);
    void releaseRam(uint64_t bytes);

    mutable std::mutex mu_;
    HddRamConfig cfg_{};
    std::ifstream file_;
    std::filesystem::path path_;
    bool open_ = false;
    HddRamStats stats_{};
    std::vector<uint8_t> scratch_raw_;
};

} // namespace hcs::memory
