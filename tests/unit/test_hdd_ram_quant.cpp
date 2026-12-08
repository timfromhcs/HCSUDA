#include "test_framework.h"

#include "memory/hdd_ram_buffer.h"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <vector>

HCS_TEST(hdd_ram_quant_f16_q8_q4_roundtrip_accuracy)
{
    constexpr size_t N = 99; /* deliberately non-multiple of 32 */
    std::vector<float> src(N);
    for (size_t i = 0; i < N; ++i) {
        src[i] = std::sin(static_cast<float>(i) * 0.17f) * 2.5f;
    }

    /* F16 round-trip */
    std::vector<uint16_t> f16(N);
    std::vector<float> f16_out(N);
    HCS_REQUIRE_OK(hcs::memory::quantizeF32ToF16(src.data(), f16.data(), N));
    HCS_REQUIRE_OK(hcs::memory::dequantizeF16ToF32(f16.data(), f16_out.data(), N));
    for (size_t i = 0; i < N; ++i) {
        CHECK_NEAR(f16_out[i], src[i], 5e-3f);
    }

    /* Q8_0 round-trip */
    size_t q8_bytes = 0;
    HCS_REQUIRE_OK(hcs::memory::quantizedByteSize(hcs::memory::QuantFormat::Q8_0, N, &q8_bytes));
    std::vector<uint8_t> q8(q8_bytes);
    std::vector<float> q8_out(N);
    HCS_REQUIRE_OK(hcs::memory::quantizeF32ToQ8_0(src.data(), q8.data(), N));
    HCS_REQUIRE_OK(hcs::memory::dequantizeQ8_0ToF32(q8.data(), q8_out.data(), N));
    for (size_t i = 0; i < N; ++i) {
        CHECK_NEAR(q8_out[i], src[i], 0.03f);
    }

    /* Q4_0 round-trip */
    size_t q4_bytes = 0;
    HCS_REQUIRE_OK(hcs::memory::quantizedByteSize(hcs::memory::QuantFormat::Q4_0, N, &q4_bytes));
    std::vector<uint8_t> q4(q4_bytes);
    std::vector<float> q4_out(N);
    HCS_REQUIRE_OK(hcs::memory::quantizeF32ToQ4_0(src.data(), q4.data(), N));
    HCS_REQUIRE_OK(hcs::memory::dequantizeQ4_0ToF32(q4.data(), q4_out.data(), N));
    double sq_err = 0.0;
    for (size_t i = 0; i < N; ++i) {
        const double d = static_cast<double>(q4_out[i]) - static_cast<double>(src[i]);
        sq_err += d * d;
    }
    const double rmse = std::sqrt(sq_err / static_cast<double>(N));
    CHECK(rmse < 0.25);
}

HCS_TEST(hdd_ram_stream_buffer_enforces_budget_and_stages)
{
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto tmp = std::filesystem::temp_directory_path() /
                     ("hcsuda-hdd-stream-" + std::to_string(stamp) + ".bin");

    constexpr size_t N = 256;
    std::vector<float> weights(N);
    for (size_t i = 0; i < N; ++i) {
        weights[i] = static_cast<float>(static_cast<int>(i) - 128) * 0.01f;
    }

    size_t q8_bytes = 0;
    HCS_REQUIRE_OK(hcs::memory::quantizedByteSize(hcs::memory::QuantFormat::Q8_0, N, &q8_bytes));
    std::vector<uint8_t> q8_disk(q8_bytes);
    HCS_REQUIRE_OK(hcs::memory::quantizeF32ToQ8_0(weights.data(), q8_disk.data(), N));

    {
        std::ofstream os(tmp, std::ios::binary);
        CHECK(os.is_open());
        os.write(reinterpret_cast<const char*>(q8_disk.data()),
                 static_cast<std::streamsize>(q8_disk.size()));
    }

    /* Tight budget: 4096 bytes allows streaming 256 elements (272 + 1024 = 1296 bytes),
       but rejects an oversized request cleanly with HCS_E_OUT_OF_MEMORY. */
    hcs::memory::HddRamConfig cfg;
    cfg.ram_budget_bytes = 4096;
    hcs::memory::HddRamStreamBuffer stream(cfg);
    HCS_REQUIRE_OK(stream.open(tmp));

    std::vector<float> deq;
    HCS_REQUIRE_OK(stream.streamAndDequantizeChunk(0, N, hcs::memory::QuantFormat::Q8_0, &deq));
    CHECK_EQ(deq.size(), N);
    for (size_t i = 0; i < N; ++i) {
        CHECK_NEAR(deq[i], weights[i], 0.02f);
    }

    /* Live re-quantize to Q4_0 and stage to active backend (Vulkan or CPU) */
    hcsInitDesc id{};
    id.struct_size = sizeof(id);
    HCS_REQUIRE_OK(hcsInit(&id));
    hcsDevice dev = nullptr;
    HCS_REQUIRE_OK(hcsGetDevice(0, &dev));
    hcsContext ctx = nullptr;
    HCS_REQUIRE_OK(hcsCreateContext(dev, nullptr, &ctx));

    std::vector<uint8_t> q4_staged;
    hcsBuffer gpu_buf = nullptr;
    HCS_REQUIRE_OK(stream.liveQuantizeAndStage(deq.data(), N, hcs::memory::QuantFormat::Q4_0,
                                               &q4_staged, ctx, &gpu_buf));
    CHECK(gpu_buf != nullptr);
    CHECK(hcsBufferSize(gpu_buf) == q4_staged.size());

    /* Verify budget overflow fails closed */
    std::vector<float> dummy(2048, 1.0f);
    std::vector<uint8_t> dummy_out;
    CHECK_EQ(stream.liveQuantizeAndStage(dummy.data(), dummy.size(),
                                         hcs::memory::QuantFormat::F32, &dummy_out),
             HCS_E_OUT_OF_MEMORY);

    const auto st = stream.stats();
    CHECK_EQ(st.hdd_bytes_read, q8_bytes);
    CHECK_EQ(st.elements_dequantized, N);
    CHECK_EQ(st.elements_quantized, N);
    CHECK(st.peak_ram_bytes <= cfg.ram_budget_bytes);
    CHECK_EQ(st.current_ram_bytes, 0u);

    hcsBufferDestroy(gpu_buf);
    hcsDestroyContext(ctx);
    hcsShutdown();
    stream.close();
    std::filesystem::remove(tmp);
}

HCS_TEST(hdd_ram_quant_overflow_rejected)
{
    size_t out_bytes = 0;
    const size_t huge = (std::numeric_limits<size_t>::max)() / 2;
    CHECK_EQ(hcs::memory::quantizedByteSize(hcs::memory::QuantFormat::F32, huge, &out_bytes),
             HCS_E_INVALID_ARGUMENT);
}

HCS_TEST(q6_k_cpu_dequant_formula)
{
    /* Hand-built block: d = 1.0 (fp16 0x3C00 at 208), scales = 1 at 192,
       all 6-bit quants = 33 (dequant = 33 - 32 = 1). Packing follows the
       dequant reference: q1 ql[l]&F | qh[l]bits01; q2 ql[l+32]&F | qh bits23;
       q3 ql[l]>>4 | qh bits45; q4 ql[l+32]>>4 | qh bits67. */
    constexpr size_t kBlockBytes = 210;
    constexpr size_t kElems = 256;
    std::vector<uint8_t> block(kBlockBytes, 0);
    block[208] = 0x00;
    block[209] = 0x3C;
    for (int i = 0; i < 16; ++i) block[192 + i] = 1;
    for (size_t n = 0; n < kElems; n += 128) {
        uint8_t* ql = block.data() + n / 2;
        uint8_t* qh = block.data() + 128 + n / 4;
        for (int l = 0; l < 32; ++l) {
            ql[l]      = static_cast<uint8_t>((ql[l] & 0xF0) | 0x1);
            ql[l + 32] = static_cast<uint8_t>((ql[l + 32] & 0xF0) | 0x1);
            ql[l]      = static_cast<uint8_t>((ql[l] & 0x0F) | 0x10);
            ql[l + 32] = static_cast<uint8_t>((ql[l + 32] & 0x0F) | 0x10);
            qh[l]      = static_cast<uint8_t>((qh[l] & 0xFC) | 0x2);
            qh[l]      = static_cast<uint8_t>((qh[l] & 0xF3) | (0x2 << 2));
            qh[l]      = static_cast<uint8_t>((qh[l] & 0xCF) | (0x2 << 4));
            qh[l]      = static_cast<uint8_t>((qh[l] & 0x3F) | (0x2 << 6));
        }
    }
    std::vector<float> out(kElems, -99.0f);
    HCS_REQUIRE_OK(hcs::memory::dequantizeQ6_KToF32(block.data(), out.data(), kElems));
    for (size_t i = 0; i < kElems; ++i) {
        if (std::fabs(out[i] - 1.0f) > 1e-6f) {
            char text[160];
            std::snprintf(text, sizeof(text), "i=%zu got=%.9g want=1.0", i, out[i]);
            hcstest::reportFailure(__FILE__, __LINE__, "q6_k_cpu_dequant_formula", text);
            return;
        }
    }
}