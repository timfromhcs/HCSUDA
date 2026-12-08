#include "memory/hdd_ram_buffer.h"

#include "core/internal.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace hcs::memory {

namespace {

constexpr uint64_t kMinAutoBudgetBytes = 16ull << 20;   /* 16 MiB floor */
constexpr uint64_t kMaxAutoBudgetBytes = 512ull << 20;  /* 512 MiB cap */
constexpr uint64_t kMinChunkBytes = 4096;
constexpr uint64_t kMaxChunkBytes = 64ull << 20;

uint64_t computeDefaultRamBudget()
{
    const uint64_t avail = hcs::hostAvailableMemory();
    if (avail == 0) {
        return 128ull << 20;
    }
    const uint64_t quarter = avail / 4;
    return std::clamp(quarter, kMinAutoBudgetBytes, kMaxAutoBudgetBytes);
}

bool checkedMulSize(size_t a, size_t b, size_t* out)
{
    if (a != 0 && b > (std::numeric_limits<size_t>::max)() / a) {
        return false;
    }
    *out = a * b;
    return true;
}

} // namespace

const char* quantFormatName(QuantFormat fmt)
{
    switch (fmt) {
    case QuantFormat::F32: return "F32";
    case QuantFormat::F16: return "F16";
    case QuantFormat::Q8_0: return "Q8_0";
    case QuantFormat::Q4_0: return "Q4_0";
    }
    return "UNKNOWN";
}

bool parseQuantFormat(const std::string& s, QuantFormat* out)
{
    if (!out) return false;
    if (s == "f32" || s == "F32") { *out = QuantFormat::F32; return true; }
    if (s == "f16" || s == "F16") { *out = QuantFormat::F16; return true; }
    if (s == "q8_0" || s == "Q8_0") { *out = QuantFormat::Q8_0; return true; }
    if (s == "q4_0" || s == "Q4_0") { *out = QuantFormat::Q4_0; return true; }
    return false;
}

hcsResult quantizedByteSize(QuantFormat fmt, size_t element_count, size_t* out_bytes)
{
    if (!out_bytes) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "quantizedByteSize", "out_bytes is null");
    }
    if (element_count == 0) {
        *out_bytes = 0;
        return HCS_SUCCESS;
    }
    size_t bytes = 0;
    switch (fmt) {
    case QuantFormat::F32:
        if (!checkedMulSize(element_count, sizeof(float), &bytes)) {
            return hcs::fail(HCS_E_INVALID_ARGUMENT, "quantizedByteSize", "F32 size overflow");
        }
        break;
    case QuantFormat::F16:
        if (!checkedMulSize(element_count, sizeof(uint16_t), &bytes)) {
            return hcs::fail(HCS_E_INVALID_ARGUMENT, "quantizedByteSize", "F16 size overflow");
        }
        break;
    case QuantFormat::Q8_0: {
        const size_t blocks = (element_count + kQuantBlockSize - 1) / kQuantBlockSize;
        if (!checkedMulSize(blocks, kQ8_0BlockBytes, &bytes)) {
            return hcs::fail(HCS_E_INVALID_ARGUMENT, "quantizedByteSize", "Q8_0 size overflow");
        }
        break;
    }
    case QuantFormat::Q4_0: {
        const size_t blocks = (element_count + kQuantBlockSize - 1) / kQuantBlockSize;
        if (!checkedMulSize(blocks, kQ4_0BlockBytes, &bytes)) {
            return hcs::fail(HCS_E_INVALID_ARGUMENT, "quantizedByteSize", "Q4_0 size overflow");
        }
        break;
    }
    default:
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "quantizedByteSize", "unknown QuantFormat");
    }
    *out_bytes = bytes;
    return HCS_SUCCESS;
}

uint16_t f32ToF16(float value)
{
    uint32_t x = 0;
    std::memcpy(&x, &value, sizeof(x));
    const uint32_t sign = (x >> 16) & 0x8000u;
    const uint32_t mant = x & 0x007FFFFFu;
    int32_t exp = static_cast<int32_t>((x >> 23) & 0xFFu) - 127 + 15;

    if (((x >> 23) & 0xFFu) == 0xFFu) {
        /* Inf or NaN */
        if (mant == 0) {
            return static_cast<uint16_t>(sign | 0x7C00u);
        }
        return static_cast<uint16_t>(sign | 0x7E00u | (mant >> 13));
    }
    if (exp <= 0) {
        if (exp < -10) {
            return static_cast<uint16_t>(sign);
        }
        const uint32_t m = mant | 0x00800000u;
        const uint32_t shift = static_cast<uint32_t>(14 - exp);
        return static_cast<uint16_t>(sign | (m >> shift));
    }
    if (exp >= 31) {
        return static_cast<uint16_t>(sign | 0x7C00u);
    }
    return static_cast<uint16_t>(sign | (static_cast<uint32_t>(exp) << 10) | (mant >> 13));
}

float f16ToF32(uint16_t bits)
{
    const uint32_t sign = static_cast<uint32_t>(bits & 0x8000u) << 16;
    const uint32_t exp = (bits >> 10) & 0x1Fu;
    const uint32_t mant = bits & 0x03FFu;
    uint32_t out = 0;

    if (exp == 0) {
        if (mant == 0) {
            out = sign;
        } else {
            uint32_t m = mant;
            uint32_t e = 127 - 15 + 1;
            while ((m & 0x0400u) == 0) {
                m <<= 1;
                --e;
            }
            m &= 0x03FFu;
            out = sign | (e << 23) | (m << 13);
        }
    } else if (exp == 31) {
        out = sign | 0x7F800000u | (mant << 13);
    } else {
        out = sign | ((exp + 127 - 15) << 23) | (mant << 13);
    }
    float res = 0.0f;
    std::memcpy(&res, &out, sizeof(res));
    return res;
}

hcsResult quantizeF32ToF16(const float* src, uint16_t* dst, size_t element_count)
{
    if (element_count == 0) return HCS_SUCCESS;
    if (!src || !dst) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "quantizeF32ToF16", "null pointer");
    }
    for (size_t i = 0; i < element_count; ++i) {
        dst[i] = f32ToF16(src[i]);
    }
    return HCS_SUCCESS;
}

hcsResult dequantizeF16ToF32(const uint16_t* src, float* dst, size_t element_count)
{
    if (element_count == 0) return HCS_SUCCESS;
    if (!src || !dst) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "dequantizeF16ToF32", "null pointer");
    }
    for (size_t i = 0; i < element_count; ++i) {
        dst[i] = f16ToF32(src[i]);
    }
    return HCS_SUCCESS;
}

hcsResult quantizeF32ToQ8_0(const float* src, uint8_t* dst, size_t element_count)
{
    if (element_count == 0) return HCS_SUCCESS;
    if (!src || !dst) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "quantizeF32ToQ8_0", "null pointer");
    }
    const size_t blocks = (element_count + kQuantBlockSize - 1) / kQuantBlockSize;
    for (size_t b = 0; b < blocks; ++b) {
        const size_t base = b * kQuantBlockSize;
        const size_t count = std::min(kQuantBlockSize, element_count - base);

        float amax = 0.0f;
        for (size_t i = 0; i < count; ++i) {
            const float v = std::fabs(src[base + i]);
            if (v > amax) amax = v;
        }
        const float d = amax / 127.0f;
        const float id = (d != 0.0f) ? (1.0f / d) : 0.0f;
        const uint16_t d_f16 = f32ToF16(d);

        uint8_t* block_ptr = dst + b * kQ8_0BlockBytes;
        std::memcpy(block_ptr, &d_f16, sizeof(d_f16));
        auto* qs = reinterpret_cast<int8_t*>(block_ptr + 2);
        for (size_t i = 0; i < count; ++i) {
            const float qf = std::round(src[base + i] * id);
            const int qi = std::clamp(static_cast<int>(qf), -127, 127);
            qs[i] = static_cast<int8_t>(qi);
        }
        for (size_t i = count; i < kQuantBlockSize; ++i) {
            qs[i] = 0;
        }
    }
    return HCS_SUCCESS;
}

hcsResult dequantizeQ8_0ToF32(const uint8_t* src, float* dst, size_t element_count)
{
    if (element_count == 0) return HCS_SUCCESS;
    if (!src || !dst) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "dequantizeQ8_0ToF32", "null pointer");
    }
    const size_t blocks = (element_count + kQuantBlockSize - 1) / kQuantBlockSize;
    for (size_t b = 0; b < blocks; ++b) {
        const size_t base = b * kQuantBlockSize;
        const size_t count = std::min(kQuantBlockSize, element_count - base);
        const uint8_t* block_ptr = src + b * kQ8_0BlockBytes;
        uint16_t d_f16 = 0;
        std::memcpy(&d_f16, block_ptr, sizeof(d_f16));
        const float d = f16ToF32(d_f16);
        const auto* qs = reinterpret_cast<const int8_t*>(block_ptr + 2);
        for (size_t i = 0; i < count; ++i) {
            dst[base + i] = static_cast<float>(qs[i]) * d;
        }
    }
    return HCS_SUCCESS;
}

hcsResult dequantizeQ6_KToF32(const uint8_t* src, float* dst, size_t element_count)
{
    /* ggml layout: 210-byte blocks of 256 elements.
     *   ql[128]  lower 4 bits
     *   qh[32]   upper 2 bits
     *   scales   int8[16]
     *   d        fp16 super-block scale
     * Reference: ggml.c dequantize_row_q6_K (ggml-org/llama.cpp, MIT),
     * fetched 2026-12-08; the element order and scale indexing follow it
     * exactly. */
    constexpr size_t kQ6_KBlockBytes = 210;
    constexpr size_t kQ6_KBlockElems = 256;
    if (element_count == 0) return HCS_SUCCESS;
    if (!src || !dst) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "dequantizeQ6_KToF32", "null pointer");
    }
    if (element_count % kQ6_KBlockElems != 0) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "dequantizeQ6_KToF32",
                         "element_count must be a multiple of 256");
    }
    const size_t blocks = element_count / kQ6_KBlockElems;
    for (size_t blk = 0; blk < blocks; ++blk) {
        const uint8_t* block = src + blk * kQ6_KBlockBytes;
        const uint8_t* ql = block;          /* 128 bytes */
        const uint8_t* qh = ql + 128;       /* 64 bytes */
        const int8_t* sc = reinterpret_cast<const int8_t*>(qh + 64); /* 16 bytes */
        constexpr size_t kDOffset = 208; /* ql[128] + qh[64] + scales[16] */
        const uint16_t d_f16 = static_cast<uint16_t>(block[kDOffset]) |
                               static_cast<uint16_t>(block[kDOffset + 1]) << 8;
        float* y = dst + blk * kQ6_KBlockElems;
        /* dequantize_row_q6_K: n steps of 128, l of 32, is = l/16 within each
         * 128-group offset by the scales pointer advancing 8 per group. */
        for (size_t n = 0; n < kQ6_KBlockElems; n += 128) {
            const uint8_t* qln = ql + (n / 2);   /* ql advances 64 per 128-group */
            const uint8_t* qhn = qh + (n / 4);   /* qh advances 32 per 128-group */
            const int8_t* scn = sc + (n / 16);   /* scales advance 8 per group */
            for (size_t l = 0; l < 32; ++l) {
                const int8_t q1 = static_cast<int8_t>((qln[l + 0] & 0xF) | (((qhn[l] >> 0) & 3) << 4)) - 32;
                const int8_t q2 = static_cast<int8_t>((qln[l + 32] & 0xF) | (((qhn[l] >> 2) & 3) << 4)) - 32;
                const int8_t q3 = static_cast<int8_t>((qln[l + 0] >> 4) | (((qhn[l] >> 4) & 3) << 4)) - 32;
                const int8_t q4 = static_cast<int8_t>((qln[l + 32] >> 4) | (((qhn[l] >> 6) & 3) << 4)) - 32;
                const size_t is = l / 16;
                const float d = f16ToF32(d_f16);
                y[n + l + 0]  = d * scn[is + 0] * static_cast<float>(q1);
                y[n + l + 32] = d * scn[is + 2] * static_cast<float>(q2);
                y[n + l + 64] = d * scn[is + 4] * static_cast<float>(q3);
                y[n + l + 96] = d * scn[is + 6] * static_cast<float>(q4);
            }
        }
    }
    return HCS_SUCCESS;
}
hcsResult quantizeF32ToQ4_0(const float* src, uint8_t* dst, size_t element_count)
{
    if (element_count == 0) return HCS_SUCCESS;
    if (!src || !dst) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "quantizeF32ToQ4_0", "null pointer");
    }
    const size_t blocks = (element_count + kQuantBlockSize - 1) / kQuantBlockSize;
    for (size_t b = 0; b < blocks; ++b) {
        const size_t base = b * kQuantBlockSize;
        const size_t count = std::min(kQuantBlockSize, element_count - base);

        float amax = 0.0f;
        float max_abs_signed = 0.0f;
        for (size_t i = 0; i < count; ++i) {
            const float v = src[base + i];
            const float av = std::fabs(v);
            if (av > amax) {
                amax = av;
                max_abs_signed = v;
            }
        }
        const float d = max_abs_signed / -8.0f;
        const float id = (d != 0.0f) ? (1.0f / d) : 0.0f;
        const uint16_t d_f16 = f32ToF16(d);

        uint8_t* block_ptr = dst + b * kQ4_0BlockBytes;
        std::memcpy(block_ptr, &d_f16, sizeof(d_f16));
        uint8_t* qs = block_ptr + 2;

        for (size_t j = 0; j < 16; ++j) {
            const float x0 = (j < count) ? src[base + j] : 0.0f;
            const float x1 = (j + 16 < count) ? src[base + j + 16] : 0.0f;

            const int xi0 = std::clamp(static_cast<int>(std::round(x0 * id + 8.5f)), 0, 15);
            const int xi1 = std::clamp(static_cast<int>(std::round(x1 * id + 8.5f)), 0, 15);
            qs[j] = static_cast<uint8_t>((xi0 & 0x0Fu) | ((xi1 & 0x0Fu) << 4));
        }
    }
    return HCS_SUCCESS;
}

hcsResult dequantizeQ4_0ToF32(const uint8_t* src, float* dst, size_t element_count)
{
    if (element_count == 0) return HCS_SUCCESS;
    if (!src || !dst) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "dequantizeQ4_0ToF32", "null pointer");
    }
    const size_t blocks = (element_count + kQuantBlockSize - 1) / kQuantBlockSize;
    for (size_t b = 0; b < blocks; ++b) {
        const size_t base = b * kQuantBlockSize;
        const size_t count = std::min(kQuantBlockSize, element_count - base);
        const uint8_t* block_ptr = src + b * kQ4_0BlockBytes;
        uint16_t d_f16 = 0;
        std::memcpy(&d_f16, block_ptr, sizeof(d_f16));
        const float d = f16ToF32(d_f16);
        const uint8_t* qs = block_ptr + 2;

        for (size_t j = 0; j < 16; ++j) {
            const uint8_t packed = qs[j];
            const int q0 = static_cast<int>(packed & 0x0Fu) - 8;
            const int q1 = static_cast<int>(packed >> 4) - 8;
            if (j < count) {
                dst[base + j] = static_cast<float>(q0) * d;
            }
            if (j + 16 < count) {
                dst[base + j + 16] = static_cast<float>(q1) * d;
            }
        }
    }
    return HCS_SUCCESS;
}

HddRamStreamBuffer::HddRamStreamBuffer(const HddRamConfig& cfg)
    : cfg_(cfg)
{
    if (cfg_.ram_budget_bytes == 0) {
        cfg_.ram_budget_bytes = computeDefaultRamBudget();
    }
    cfg_.chunk_bytes = std::clamp(cfg_.chunk_bytes, kMinChunkBytes, kMaxChunkBytes);
    stats_.ram_budget_bytes = cfg_.ram_budget_bytes;
}

HddRamStreamBuffer::~HddRamStreamBuffer()
{
    close();
}

hcsResult HddRamStreamBuffer::open(const std::filesystem::path& file_path)
{
    std::lock_guard<std::mutex> lock(mu_);
    if (open_) {
        file_.close();
        open_ = false;
    }

    std::error_code ec;
    if (!std::filesystem::is_regular_file(file_path, ec)) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "HddRamStreamBuffer::open",
                         "path is not a regular file: " + file_path.string());
    }
    const uint64_t fsize = std::filesystem::file_size(file_path, ec);
    if (ec) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "HddRamStreamBuffer::open",
                         "failed to query file size: " + ec.message());
    }

    file_.open(file_path, std::ios::binary);
    if (!file_.is_open()) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "HddRamStreamBuffer::open",
                         "failed to open file: " + file_path.string());
    }

    path_ = file_path;
    open_ = true;
    stats_.file_size_bytes = fsize;
    return HCS_SUCCESS;
}

void HddRamStreamBuffer::close()
{
    std::lock_guard<std::mutex> lock(mu_);
    if (file_.is_open()) {
        file_.close();
    }
    open_ = false;
    scratch_raw_.clear();
    scratch_raw_.shrink_to_fit();
    stats_.current_ram_bytes = 0;
}

hcsResult HddRamStreamBuffer::reserveRam(uint64_t bytes)
{
    if (bytes > stats_.ram_budget_bytes ||
        stats_.current_ram_bytes > stats_.ram_budget_bytes - bytes) {
        return hcs::fail(HCS_E_OUT_OF_MEMORY, "HddRamStreamBuffer::reserveRam",
                         "RAM buffer budget exceeded; evict or lower chunk size");
    }
    const uint64_t avail = hcs::hostAvailableMemory();
    if (avail > 0 && bytes > avail / 2) {
        return hcs::fail(HCS_E_OUT_OF_MEMORY, "HddRamStreamBuffer::reserveRam",
                         "requested chunk exceeds 50% of currently available host RAM");
    }
    stats_.current_ram_bytes += bytes;
    if (stats_.current_ram_bytes > stats_.peak_ram_bytes) {
        stats_.peak_ram_bytes = stats_.current_ram_bytes;
    }
    return HCS_SUCCESS;
}

void HddRamStreamBuffer::releaseRam(uint64_t bytes)
{
    if (bytes >= stats_.current_ram_bytes) {
        stats_.current_ram_bytes = 0;
    } else {
        stats_.current_ram_bytes -= bytes;
    }
}

hcsResult HddRamStreamBuffer::readChunk(uint64_t file_offset, uint64_t byte_len,
                                        std::vector<uint8_t>* out_raw)
{
    if (!out_raw) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "HddRamStreamBuffer::readChunk", "out_raw is null");
    }
    std::lock_guard<std::mutex> lock(mu_);
    if (!open_) {
        return hcs::fail(HCS_E_NOT_INITIALIZED, "HddRamStreamBuffer::readChunk", "stream not open");
    }
    if (file_offset > stats_.file_size_bytes ||
        byte_len > stats_.file_size_bytes - file_offset) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "HddRamStreamBuffer::readChunk",
                         "read range exceeds file size");
    }
    if (byte_len == 0) {
        out_raw->clear();
        return HCS_SUCCESS;
    }

    const hcsResult r = reserveRam(byte_len);
    if (r != HCS_SUCCESS) {
        return r;
    }

    out_raw->resize(static_cast<size_t>(byte_len));
    file_.clear();
    file_.seekg(static_cast<std::streamoff>(file_offset), std::ios::beg);
    file_.read(reinterpret_cast<char*>(out_raw->data()), static_cast<std::streamsize>(byte_len));
    if (!file_) {
        out_raw->clear();
        releaseRam(byte_len);
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "HddRamStreamBuffer::readChunk",
                         "HDD read failed");
    }

    stats_.hdd_bytes_read += byte_len;
    stats_.chunks_processed += 1;
    releaseRam(byte_len);
    return HCS_SUCCESS;
}

hcsResult HddRamStreamBuffer::streamAndDequantizeChunk(uint64_t file_offset,
                                                       size_t element_count,
                                                       QuantFormat src_fmt,
                                                       std::vector<float>* out_f32)
{
    if (!out_f32) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "streamAndDequantizeChunk", "out_f32 is null");
    }
    size_t src_bytes = 0;
    const hcsResult sz_res = quantizedByteSize(src_fmt, element_count, &src_bytes);
    if (sz_res != HCS_SUCCESS) return sz_res;

    size_t dst_bytes = 0;
    const hcsResult dst_res = quantizedByteSize(QuantFormat::F32, element_count, &dst_bytes);
    if (dst_res != HCS_SUCCESS) return dst_res;

    std::lock_guard<std::mutex> lock(mu_);
    if (!open_) {
        return hcs::fail(HCS_E_NOT_INITIALIZED, "streamAndDequantizeChunk", "stream not open");
    }
    if (file_offset > stats_.file_size_bytes ||
        src_bytes > stats_.file_size_bytes - file_offset) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "streamAndDequantizeChunk",
                         "chunk range exceeds file size");
    }
    if (element_count == 0) {
        out_f32->clear();
        return HCS_SUCCESS;
    }

    const uint64_t total_ram_needed = static_cast<uint64_t>(src_bytes) + static_cast<uint64_t>(dst_bytes);
    const hcsResult mem_res = reserveRam(total_ram_needed);
    if (mem_res != HCS_SUCCESS) return mem_res;

    scratch_raw_.resize(src_bytes);
    out_f32->resize(element_count);

    file_.clear();
    file_.seekg(static_cast<std::streamoff>(file_offset), std::ios::beg);
    file_.read(reinterpret_cast<char*>(scratch_raw_.data()), static_cast<std::streamsize>(src_bytes));
    if (!file_) {
        out_f32->clear();
        releaseRam(total_ram_needed);
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "streamAndDequantizeChunk", "HDD read failed");
    }

    hcsResult dq_res = HCS_SUCCESS;
    switch (src_fmt) {
    case QuantFormat::F32:
        std::memcpy(out_f32->data(), scratch_raw_.data(), src_bytes);
        break;
    case QuantFormat::F16:
        dq_res = dequantizeF16ToF32(reinterpret_cast<const uint16_t*>(scratch_raw_.data()),
                                      out_f32->data(), element_count);
        break;
    case QuantFormat::Q8_0:
        dq_res = dequantizeQ8_0ToF32(scratch_raw_.data(), out_f32->data(), element_count);
        break;
    case QuantFormat::Q4_0:
        dq_res = dequantizeQ4_0ToF32(scratch_raw_.data(), out_f32->data(), element_count);
        break;
    }

    if (dq_res == HCS_SUCCESS) {
        stats_.hdd_bytes_read += src_bytes;
        stats_.elements_dequantized += element_count;
        stats_.chunks_processed += 1;
    }
    releaseRam(total_ram_needed);
    return dq_res;
}

hcsResult HddRamStreamBuffer::liveQuantizeAndStage(const float* src_f32,
                                                   size_t element_count,
                                                   QuantFormat dst_fmt,
                                                   std::vector<uint8_t>* out_quantized,
                                                   hcsContext ctx,
                                                   hcsBuffer* out_gpu_buf)
{
    if (!out_quantized) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "liveQuantizeAndStage", "out_quantized is null");
    }
    if (element_count > 0 && !src_f32) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "liveQuantizeAndStage", "src_f32 is null");
    }
    size_t dst_bytes = 0;
    const hcsResult sz_res = quantizedByteSize(dst_fmt, element_count, &dst_bytes);
    if (sz_res != HCS_SUCCESS) return sz_res;

    std::lock_guard<std::mutex> lock(mu_);
    if (element_count == 0) {
        out_quantized->clear();
        return HCS_SUCCESS;
    }

    const hcsResult mem_res = reserveRam(dst_bytes);
    if (mem_res != HCS_SUCCESS) return mem_res;

    out_quantized->resize(dst_bytes);
    hcsResult q_res = HCS_SUCCESS;
    switch (dst_fmt) {
    case QuantFormat::F32:
        std::memcpy(out_quantized->data(), src_f32, dst_bytes);
        break;
    case QuantFormat::F16:
        q_res = quantizeF32ToF16(src_f32, reinterpret_cast<uint16_t*>(out_quantized->data()),
                                 element_count);
        break;
    case QuantFormat::Q8_0:
        q_res = quantizeF32ToQ8_0(src_f32, out_quantized->data(), element_count);
        break;
    case QuantFormat::Q4_0:
        q_res = quantizeF32ToQ4_0(src_f32, out_quantized->data(), element_count);
        break;
    }

    if (q_res == HCS_SUCCESS) {
        stats_.elements_quantized += element_count;
        if (ctx != nullptr && out_gpu_buf != nullptr) {
            hcsBufferDesc bd{};
            bd.struct_size = sizeof(bd);
            bd.usage = HCS_BUFFER_USAGE_STORAGE | HCS_BUFFER_USAGE_HOST_VISIBLE |
                       HCS_BUFFER_USAGE_TRANSFER_SRC | HCS_BUFFER_USAGE_TRANSFER_DST;
            bd.size = static_cast<uint64_t>(dst_bytes);
            hcsBuffer buf = nullptr;
            q_res = hcsBufferCreate(ctx, &bd, &buf);
            if (q_res == HCS_SUCCESS) {
                q_res = hcsBufferUpload(buf, 0, out_quantized->data(), dst_bytes);
                if (q_res == HCS_SUCCESS) {
                    *out_gpu_buf = buf;
                } else {
                    hcsBufferDestroy(buf);
                }
            }
        }
    }

    releaseRam(dst_bytes);
    return q_res;
}

void HddRamStreamBuffer::evictAll()
{
    std::lock_guard<std::mutex> lock(mu_);
    scratch_raw_.clear();
    scratch_raw_.shrink_to_fit();
    stats_.current_ram_bytes = 0;
}

HddRamStats HddRamStreamBuffer::stats() const
{
    std::lock_guard<std::mutex> lock(mu_);
    return stats_;
}

bool HddRamStreamBuffer::isOpen() const
{
    std::lock_guard<std::mutex> lock(mu_);
    return open_;
}

} // namespace hcs::memory
