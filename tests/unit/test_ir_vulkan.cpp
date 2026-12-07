#include "test_framework.h"
#include "test_helpers.h"
#include "memory/hdd_ram_buffer.h"

#include <cmath>
#include <cstring>
#include <vector>

/*
 * The SPIR-V bytes below are generated at build time by:
 *   hcscc tests/fixtures/ir/vecadd.hcsir -> GLSL -> glslc -> spv_ir_vecadd.cpp
 * This test therefore proves that an HCSIR module can reach real Vulkan execution,
 * not merely that a shader compiles.
 */
extern const unsigned char hcs_spv_ir_vecadd[];
extern const unsigned int hcs_spv_ir_vecadd_len;
extern const unsigned char hcs_spv_ir_bitops[];
extern const unsigned int hcs_spv_ir_bitops_len;
extern const unsigned char hcs_spv_dequant_q8_0[];
extern const unsigned char hcs_spv_gemv_q8_0[];
extern const unsigned int hcs_spv_gemv_q8_0_len;
extern const unsigned int hcs_spv_dequant_q8_0_len;

/* V20-009: an HCSIR module using the integer bitwise/shift opcodes (V19-006) must
 * lower to GLSL with (count & 31u) masking, compile, and compute the exact pattern
 * on the GPU. Expected: ((i & 15) | 8) ^ 1 << 1 >> 2 ∈ {4,5,6,7}. */
HCS_TEST(hcsir_generated_bitwise_spirv_runs_on_vulkan)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }
    hcsProgram program = nullptr;
    HCS_REQUIRE_OK(hcsProgramCreateSpirv(
        session.context, hcs_spv_ir_bitops, hcs_spv_ir_bitops_len, &program));
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelFromProgram(program, &kernel));

    const uint32_t n = 1024;
    std::vector<float> out(n, -99.0f);
    hcsBuffer buf = nullptr;
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), nullptr, &buf));

    auto desc = testutil::makeDispatch({buf}, n / 64, nullptr, 0);
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
    HCS_REQUIRE_OK(hcsBufferDownload(buf, 0, out.data(), n * sizeof(float)));

    uint32_t mismatches = 0;
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t expect = (((i & 15u) | 8u) ^ 1u) << 1u >> 2u;
        if (out[i] != static_cast<float>(expect)) {
            if (++mismatches <= 3) {
                std::printf("  mismatch i=%u got %.1f want %u\n", i, out[i], expect);
            }
        }
    }
    CHECK_EQ(mismatches, 0u);

    hcsKernelDestroy(kernel);
    hcsProgramDestroy(program);
    hcsBufferDestroy(buf);
}

HCS_TEST(hcsir_generated_spirv_runs_on_vulkan)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }

    hcsProgram program = nullptr;
    HCS_REQUIRE_OK(hcsProgramCreateSpirv(
        session.context, hcs_spv_ir_vecadd, hcs_spv_ir_vecadd_len, &program));
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelFromProgram(program, &kernel));

    const uint32_t n = 4096;
    std::vector<float> a(n), b(n), c(n, 0.0f);
    testutil::fillPattern(a, 1.0f, 11);
    testutil::fillPattern(b, 1.0f, 12);

    hcsBuffer bufs[3]{};
    for (uint32_t i = 0; i < 3; ++i) {
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), nullptr, &bufs[i]));
    }
    HCS_REQUIRE_OK(hcsBufferUpload(bufs[0], 0, a.data(), n * sizeof(float)));
    HCS_REQUIRE_OK(hcsBufferUpload(bufs[1], 0, b.data(), n * sizeof(float)));

    const float alpha = 1.25f;
    auto desc = testutil::makeDispatch({bufs[0], bufs[1], bufs[2]}, n / 64, &alpha, sizeof(alpha));
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
    HCS_REQUIRE_OK(hcsBufferDownload(bufs[2], 0, c.data(), n * sizeof(float)));

    for (uint32_t i = 0; i < n; ++i) {
        const float picked = b[i] > 0.0f ? a[i] : b[i];
        const double expected = static_cast<double>(alpha) * static_cast<double>(b[i]) +
                                static_cast<double>(picked);
        CHECK_NEAR(c[i], expected, 2e-5);
    }

    hcsKernelDestroy(kernel);
    hcsProgramDestroy(program);
    for (hcsBuffer buffer : bufs) {
        hcsBufferDestroy(buffer);
    }
}

HCS_TEST(hcsir_program_rejects_invalid_spirv)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }

    hcsProgram program = nullptr;
    const uint32_t badMagic = 0xDEADBEEFu;
    CHECK_EQ(hcsProgramCreateSpirv(session.context, &badMagic, sizeof(badMagic), &program),
             HCS_E_SPIRV_INVALID);
    const unsigned char unaligned[5] = {1, 2, 3, 4, 5};
    CHECK_EQ(hcsProgramCreateSpirv(session.context, unaligned, sizeof(unaligned), &program),
             HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(hcsProgramCreateSpirv(session.context, nullptr, 0, &program),
             HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(hcsKernelFromProgram(nullptr, nullptr), HCS_E_INVALID_ARGUMENT);
}

HCS_TEST(hcsir_program_rejects_truncated_and_oversized_spirv)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }

    hcsProgram program = nullptr;
    const uint32_t words[5] = {0x07230203u, 0u, 0u, 0u, 0u};
    for (size_t wordCount = 1; wordCount < 5; ++wordCount) {
        CHECK_EQ(hcsProgramCreateSpirv(session.context, words, wordCount * sizeof(uint32_t),
                                       &program),
                 HCS_E_SPIRV_INVALID);
    }
    CHECK(program == nullptr);

    std::vector<unsigned char> oversized(8u * 1024u * 1024u + 4, 0);
    CHECK_EQ(hcsProgramCreateSpirv(session.context, oversized.data(), oversized.size(), &program),
             HCS_E_INVALID_ARGUMENT);
    CHECK(program == nullptr);
}

HCS_TEST(hcsir_program_is_unsupported_on_cpu_backend)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_CPU)) {
        hcstest::reportSkip("no CPU device available");
        return;
    }
    hcsProgram program = nullptr;
    const hcsResult result = hcsProgramCreateSpirv(
        session.context, hcs_spv_ir_vecadd, hcs_spv_ir_vecadd_len, &program);
    CHECK_EQ(result, HCS_E_UNSUPPORTED_FEATURE);
}

HCS_TEST(hcsir_program_rejects_malformed_spirv_layout)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }

    // Only exercise module intake. Never dispatch any of these malformed modules.
    const uint32_t modules[][6] = {
        {0x07230203u, 0x00010000u, 0u, 1u, 1u, 0x00010000u}, // reserved header word
        {0x07230203u, 0x00010000u, 0u, 0u, 0u, 0x00010000u}, // zero ID bound
        {0x07230203u, 0x00010000u, 0u, 1u, 0u, 0u},          // zero word count
        {0x07230203u, 0x00010000u, 0u, 1u, 0u, 0x00020011u}, // missing operand
    };
    for (const auto& module : modules) {
        hcsProgram program = nullptr;
        const hcsResult result = hcsProgramCreateSpirv(session.context, module, sizeof(module),
                                                       &program);
        const bool returnedProgram = program != nullptr;
        hcsProgramDestroy(program);
        CHECK_EQ(result, HCS_E_SPIRV_INVALID);
        CHECK(!returnedProgram);
    }
}

/* V21-006: V21 kernels must also dispatch through the generic hcsProgram
   path (foreign SPIR-V consumers), not only via the built-in registry. */
HCS_TEST(v21_dequant_program_path_runs_on_vulkan)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }
    hcsProgram program = nullptr;
    HCS_REQUIRE_OK(hcsProgramCreateSpirv(
        session.context, hcs_spv_dequant_q8_0, hcs_spv_dequant_q8_0_len, &program));
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelFromProgram(program, &kernel));

    /* Quantize 256 elements with the CPU oracle, dispatch through the program
       path, compare against the same oracle dequant. */
    constexpr uint32_t kN = 256;
    std::vector<float> src(kN);
    testutil::fillPattern(src, 0.25f, 211);
    std::vector<uint8_t> packed(kN / 32 * 34);
    HCS_REQUIRE_OK(hcs::memory::quantizeF32ToQ8_0(src.data(), packed.data(), kN));
    std::vector<uint32_t> words((kN / 32 * 34 + 3) / 4, 0u);
    for (size_t b = 0; b < packed.size(); ++b) {
        words[b >> 2] |= static_cast<uint32_t>(packed[b]) << ((b & 3u) * 8u);
    }

    hcsBuffer q = nullptr, out = nullptr;
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, words.size() * sizeof(uint32_t), words.data(), &q));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, kN * sizeof(float), nullptr, &out));
    testutil::PushConsts push{};
    push.u0 = kN;
    auto desc = testutil::makeDispatch({q, out}, kN / 64, &push, sizeof(push));
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
    std::vector<float> got(kN, 0.0f);
    HCS_REQUIRE_OK(hcsBufferDownload(out, 0, got.data(), kN * sizeof(float)));
    std::vector<float> want(kN, 0.0f);
    HCS_REQUIRE_OK(hcs::memory::dequantizeQ8_0ToF32(packed.data(), want.data(), kN));
    for (uint32_t i = 0; i < kN; ++i) {
        if (std::fabs(got[i] - want[i]) > 1e-6f) {
            char text[160];
            std::snprintf(text, sizeof(text), "i=%u got=%.9g want=%.9g", i, got[i], want[i]);
            hcstest::reportFailure(__FILE__, __LINE__, "v21_dequant_program_path_runs_on_vulkan", text);
            hcsBufferDestroy(q); hcsBufferDestroy(out);
            hcsProgramDestroy(program);
            return;
        }
    }
    hcsBufferDestroy(q); hcsBufferDestroy(out);
    hcsProgramDestroy(program);
}

/* V21-006: the fused Q8_0 GEMV must also dispatch through the generic
   hcsProgram path (foreign SPIR-V consumers). */
HCS_TEST(v21_gemv_program_path_runs_on_vulkan)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }
    hcsProgram program = nullptr;
    HCS_REQUIRE_OK(hcsProgramCreateSpirv(
        session.context, hcs_spv_gemv_q8_0, hcs_spv_gemv_q8_0_len, &program));
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelFromProgram(program, &kernel));

    /* 2 rows x 64 cols: 2 blocks/row, word-aligned stride. */
    constexpr uint32_t kRows = 2, kCols = 64;
    constexpr size_t kRowBytes = static_cast<size_t>((kCols + 31) / 32) * 34;
    const uint32_t rowWords = static_cast<uint32_t>((kRowBytes + 3) / 4);
    std::vector<float> w(kRows * kCols), x(kCols);
    testutil::fillPattern(w, 0.5f, 223);
    testutil::fillPattern(x, 1.25f, 227);
    std::vector<uint8_t> packed(rowWords * 4 * kRows, 0u);
    for (uint32_t r = 0; r < kRows; ++r) {
        HCS_REQUIRE_OK(hcs::memory::quantizeF32ToQ8_0(
            w.data() + static_cast<size_t>(r) * kCols,
            packed.data() + r * rowWords * 4, kCols));
    }
    std::vector<uint32_t> words(rowWords * kRows, 0u);
    for (size_t b = 0; b < packed.size(); ++b) {
        words[b >> 2] |= static_cast<uint32_t>(packed[b]) << ((b & 3u) * 8u);
    }

    hcsBuffer q = nullptr, xv = nullptr, out = nullptr;
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, words.size() * sizeof(uint32_t), words.data(), &q));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, kCols * sizeof(float), x.data(), &xv));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, kRows * sizeof(float), nullptr, &out));
    testutil::PushConsts push{};
    push.u0 = kRows;
    std::memcpy(&push.f0, &kCols, sizeof(kCols));
    push.u1 = rowWords;
    auto desc = testutil::makeDispatch({q, xv, out}, kRows, &push, sizeof(push));
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
    std::vector<float> got(kRows, 0.0f);
    HCS_REQUIRE_OK(hcsBufferDownload(out, 0, got.data(), kRows * sizeof(float)));
    for (uint32_t r = 0; r < kRows; ++r) {
        std::vector<float> row(kCols);
        HCS_REQUIRE_OK(hcs::memory::dequantizeQ8_0ToF32(
            packed.data() + r * rowWords * 4, row.data(), kCols));
        float acc = 0.0f;
        for (uint32_t k = 0; k < kCols; ++k) acc += row[k] * x[k];
        if (std::fabs(got[r] - acc) > 1e-4f) {
            char text[160];
            std::snprintf(text, sizeof(text), "row=%u got=%.9g want=%.9g", r, got[r], acc);
            hcstest::reportFailure(__FILE__, __LINE__, "v21_gemv_program_path_runs_on_vulkan", text);
            hcsBufferDestroy(q); hcsBufferDestroy(xv); hcsBufferDestroy(out);
            hcsProgramDestroy(program);
            return;
        }
    }
    hcsBufferDestroy(q); hcsBufferDestroy(xv); hcsBufferDestroy(out);
    hcsProgramDestroy(program);
}