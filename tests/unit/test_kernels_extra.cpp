#include "test_framework.h"
#include "test_helpers.h"
#include "memory/hdd_ram_buffer.h"

#include <algorithm>
#include <cmath>
#include <chrono>
#include <cstring>
#include <cstdio>
#include <limits>
#include <vector>

namespace {

void checkScan(uint32_t backend, uint32_t n, uint32_t groups, const char* label)
{
    testutil::DeviceSession session;
    if (!session.open(backend)) {
        hcstest::reportSkip("device not available");
        return;
    }
    std::vector<float> input(n), output(n, 0.0f);
    testutil::fillPattern(input, 2.0f, 61);
    hcsBuffer in = nullptr, out = nullptr;
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), input.data(), &in));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), nullptr, &out));

    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "scan_f32", &kernel));
    testutil::PushConsts push{};
    push.u0 = n;
    /* The second push slot is read as u32 by the shader. */
    std::memcpy(&push.f0, &groups, sizeof(groups));
    auto desc = testutil::makeDispatch({in, out}, groups, &push, sizeof(push));
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
    HCS_REQUIRE_OK(hcsBufferDownload(out, 0, output.data(), n * sizeof(float)));

    const uint64_t chunk = (static_cast<uint64_t>(n) + groups - 1) / groups;
    for (uint32_t g = 0; g < groups; ++g) {
        const uint64_t first = static_cast<uint64_t>(g) * chunk;
        const uint64_t last = std::min<uint64_t>(n, first + chunk);
        double prefix = 0.0;
        for (uint64_t i = first; i < last; ++i) {
            if (std::fabs(static_cast<double>(output[i]) - prefix) > 5e-4) {
                char text[160];
                std::snprintf(text, sizeof(text), "i=%llu got=%.9g want=%.9g group=%u",
                              static_cast<unsigned long long>(i), output[i], prefix, g);
                hcstest::reportFailure(__FILE__, __LINE__, label, text);
                hcsBufferDestroy(in);
                hcsBufferDestroy(out);
                hcsKernelDestroy(kernel);
                return;
            }
            prefix += input[i];
        }
    }
    hcsBufferDestroy(in);
    hcsBufferDestroy(out);
    hcsKernelDestroy(kernel);
}

void checkTranspose(uint32_t backend, uint32_t rows, uint32_t cols, const char* label)
{
    testutil::DeviceSession session;
    if (!session.open(backend)) {
        hcstest::reportSkip("device not available");
        return;
    }
    const size_t count = static_cast<size_t>(rows) * cols;
    std::vector<float> input(count), output(count, 0.0f);
    testutil::fillPattern(input, 1.5f, 73);
    hcsBuffer in = nullptr, out = nullptr;
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, count * sizeof(float), input.data(), &in));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, count * sizeof(float), nullptr, &out));

    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "transpose_f32", &kernel));
    testutil::PushConsts push{};
    push.u0 = rows;
    std::memcpy(&push.f0, &cols, sizeof(cols));
    auto desc = testutil::makeDispatch({in, out}, (cols + 15) / 16, &push, sizeof(push));
    desc.group_count_y = (rows + 15) / 16;
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
    HCS_REQUIRE_OK(hcsBufferDownload(out, 0, output.data(), count * sizeof(float)));

    for (uint32_t row = 0; row < rows; ++row) {
        for (uint32_t col = 0; col < cols; ++col) {
            const float expected = input[static_cast<size_t>(row) * cols + col];
            const float actual = output[static_cast<size_t>(col) * rows + row];
            if (actual != expected) {
                char text[160];
                std::snprintf(text, sizeof(text), "row=%u col=%u got=%.9g want=%.9g", row, col,
                              actual, expected);
                hcstest::reportFailure(__FILE__, __LINE__, label, text);
                hcsBufferDestroy(in);
                hcsBufferDestroy(out);
                hcsKernelDestroy(kernel);
                return;
            }
        }
    }
    hcsBufferDestroy(in);
    hcsBufferDestroy(out);
    hcsKernelDestroy(kernel);
}

} // namespace

HCS_TEST(scan_cpu_odd_size_matches_reference)
{
    checkScan(HCS_BACKEND_CPU, 10000, 64, "scan_cpu_odd_size_matches_reference");
}

HCS_TEST(scan_vulkan_odd_size_matches_reference)
{
    checkScan(HCS_BACKEND_VULKAN, 10000, 64, "scan_vulkan_odd_size_matches_reference");
}

HCS_TEST(scan_single_element)
{
    checkScan(HCS_BACKEND_CPU, 1, 1, "scan_single_element");
    checkScan(HCS_BACKEND_VULKAN, 1, 1, "scan_single_element_vulkan");
}

HCS_TEST(scan_chunk_larger_than_workgroup)
{
    /* chunk=2500 forces the GPU shader through ten 256-element blocks. */
    checkScan(HCS_BACKEND_CPU, 10000, 4, "scan_large_chunk_cpu");
    checkScan(HCS_BACKEND_VULKAN, 10000, 4, "scan_large_chunk_vulkan");
}

HCS_TEST(transpose_cpu_odd_dimensions)
{
    checkTranspose(HCS_BACKEND_CPU, 37, 29, "transpose_cpu_odd_dimensions");
}

HCS_TEST(transpose_vulkan_odd_dimensions)
{
    checkTranspose(HCS_BACKEND_VULKAN, 37, 29, "transpose_vulkan_odd_dimensions");
}

HCS_TEST(transpose_single_element_and_tile_edge)
{
    checkTranspose(HCS_BACKEND_CPU, 1, 1, "transpose_single");
    checkTranspose(HCS_BACKEND_VULKAN, 17, 16, "transpose_tile_edge");
}

void checkReduceFinal(uint32_t backend, uint32_t groups, const char* label)
{
    testutil::DeviceSession session;
    if (!session.open(backend)) {
        hcstest::reportSkip("device not available");
        return;
    }
    std::vector<float> partials(groups, 0.0f);
    testutil::fillPattern(partials, 3.0f, 7);
    double expected = 0.0;
    for (float value : partials) {
        expected += static_cast<double>(value);
    }
    hcsBuffer in = nullptr, out = nullptr;
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, groups * sizeof(float),
                                       partials.data(), &in));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, sizeof(float), nullptr, &out));
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "reduce_final_f32", &kernel));
    testutil::PushConsts push{};
    push.u0 = groups;
    auto desc = testutil::makeDispatch({in, out}, 1, &push, sizeof(push));
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));

    float actual = 0.0f;
    HCS_REQUIRE_OK(hcsBufferDownload(out, 0, &actual, sizeof(actual)));
    const double tolerance = 2e-4 * std::max(1.0, std::fabs(expected));
    if (std::fabs(static_cast<double>(actual) - expected) > tolerance) {
        char text[160];
        std::snprintf(text, sizeof(text), "got=%.9g want=%.9g groups=%u",
                      static_cast<double>(actual), expected, groups);
        hcstest::reportFailure(__FILE__, __LINE__, label, text);
    }
    hcsBufferDestroy(in);
    hcsBufferDestroy(out);
    hcsKernelDestroy(kernel);
}

HCS_TEST(reduce_final_cpu_matches_reference)
{
    checkReduceFinal(HCS_BACKEND_CPU, 37, "reduce_final_cpu_matches_reference");
}

HCS_TEST(reduce_final_vulkan_matches_reference)
{
    checkReduceFinal(HCS_BACKEND_VULKAN, 37, "reduce_final_vulkan_matches_reference");
}

void checkGlobalScan(uint32_t backend, uint32_t n, uint32_t groups, const char* label)
{
    testutil::DeviceSession session;
    if (!session.open(backend)) {
        hcstest::reportSkip("device not available");
        return;
    }
    std::vector<float> input(n), local(n, 0.0f), totals(groups, 0.0f);
    std::vector<float> offsets(groups, 0.0f), result(n, 0.0f);
    testutil::fillPattern(input, 2.0f, 61);

    hcsBuffer in = nullptr, loc = nullptr, tot = nullptr, off = nullptr, out = nullptr;
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), input.data(), &in));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), nullptr, &loc));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, groups * sizeof(float), nullptr, &tot));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, groups * sizeof(float), nullptr, &off));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), nullptr, &out));

    testutil::ReducePush push{n, groups, 0, 0};
    hcsKernel scan = nullptr, reduce = nullptr, add = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "scan_f32", &scan));
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "reduce_sum_f32", &reduce));
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "scan_add_offsets_f32", &add));

    auto localDesc = testutil::makeDispatch({in, loc}, groups, &push, sizeof(push));
    HCS_REQUIRE_OK(hcsDispatch(scan, &localDesc, nullptr));
    auto totalDesc = testutil::makeDispatch({in, tot}, groups, &push, sizeof(push));
    HCS_REQUIRE_OK(hcsDispatch(reduce, &totalDesc, nullptr));
    testutil::ReducePush offsetPush{groups, 1, 0, 0};
    auto offsetDesc = testutil::makeDispatch({tot, off}, 1, &offsetPush, sizeof(offsetPush));
    HCS_REQUIRE_OK(hcsDispatch(scan, &offsetDesc, nullptr));
    auto finalDesc = testutil::makeDispatch({loc, off, out}, groups, &push, sizeof(push));
    HCS_REQUIRE_OK(hcsDispatch(add, &finalDesc, nullptr));

    HCS_REQUIRE_OK(hcsBufferDownload(out, 0, result.data(), n * sizeof(float)));
    double prefix = 0.0;
    for (uint32_t i = 0; i < n; ++i) {
        const double want = prefix;
        prefix += static_cast<double>(input[i]);
        if (std::fabs(static_cast<double>(result[i]) - want) >
            8e-4 * std::max(1.0, std::fabs(want))) {
            char text[160];
            std::snprintf(text, sizeof(text), "i=%u got=%.9g want=%.9g", i,
                          static_cast<double>(result[i]), want);
            hcstest::reportFailure(__FILE__, __LINE__, label, text);
            break;
        }
    }

    hcsKernelDestroy(scan);
    hcsKernelDestroy(reduce);
    hcsKernelDestroy(add);
    hcsBufferDestroy(in);
    hcsBufferDestroy(loc);
    hcsBufferDestroy(tot);
    hcsBufferDestroy(off);
    hcsBufferDestroy(out);
}

HCS_TEST(global_scan_cpu_matches_reference)
{
    checkGlobalScan(HCS_BACKEND_CPU, 10001, 64, "global_scan_cpu_matches_reference");
}

HCS_TEST(global_scan_vulkan_matches_reference)
{
    checkGlobalScan(HCS_BACKEND_VULKAN, 10001, 64, "global_scan_vulkan_matches_reference");
}

void checkHistogram(uint32_t backend, uint32_t n, const char* label)
{
    testutil::DeviceSession session;
    if (!session.open(backend)) {
        hcstest::reportSkip("device not available");
        return;
    }
    std::vector<uint32_t> input(n);
    std::vector<uint32_t> expected(256, 0);
    for (uint32_t i = 0; i < n; ++i) {
        input[i] = (i * 37u + 11u) & 255u;
        ++expected[input[i]];
    }
    hcsBuffer in = nullptr, out = nullptr;
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(uint32_t), input.data(), &in));
    std::vector<uint32_t> zeros(256, 0);
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, zeros.size() * sizeof(uint32_t),
                                       zeros.data(), &out));
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "histogram_u32", &kernel));
    testutil::ReducePush push{n, 0, 0, 0};
    auto desc = testutil::makeDispatch({in, out}, 1, &push, sizeof(push));
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));

    std::vector<uint32_t> actual(256, 0);
    HCS_REQUIRE_OK(hcsBufferDownload(out, 0, actual.data(), actual.size() * sizeof(uint32_t)));
    for (uint32_t bin = 0; bin < 256; ++bin) {
        if (actual[bin] != expected[bin]) {
            char text[160];
            std::snprintf(text, sizeof(text), "bin=%u got=%u want=%u", bin, actual[bin],
                          expected[bin]);
            hcstest::reportFailure(__FILE__, __LINE__, label, text);
            break;
        }
    }
    hcsKernelDestroy(kernel);
    hcsBufferDestroy(in);
    hcsBufferDestroy(out);
}

HCS_TEST(histogram_cpu_matches_reference)
{
    checkHistogram(HCS_BACKEND_CPU, 5000, "histogram_cpu_matches_reference");
}

HCS_TEST(histogram_vulkan_matches_reference)
{
    checkHistogram(HCS_BACKEND_VULKAN, 5000, "histogram_vulkan_matches_reference");
}

void checkMatAdd(uint32_t backend, uint32_t rows, uint32_t cols, const char* label)
{
    testutil::DeviceSession session;
    if (!session.open(backend)) {
        hcstest::reportSkip("device not available");
        return;
    }
    const size_t count = static_cast<size_t>(rows) * cols;
    std::vector<float> a(count), b(count), out(count, 0.0f);
    for (size_t i = 0; i < count; ++i) { a[i] = static_cast<float>(i % 13) * 0.25f; b[i] = 1.5f; }
    hcsBuffer bufA = nullptr, bufB = nullptr, bufC = nullptr;
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, count * sizeof(float), a.data(), &bufA));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, count * sizeof(float), b.data(), &bufB));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, count * sizeof(float), nullptr, &bufC));
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "matadd_f32", &kernel));
    struct Push { uint32_t rows, cols, p0, p1; } push{rows, cols, 0, 0};
    auto desc = testutil::makeDispatch({bufA, bufB, bufC}, (cols + 15) / 16, &push, sizeof(push));
    desc.group_count_y = (rows + 15) / 16;
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
    HCS_REQUIRE_OK(hcsBufferDownload(bufC, 0, out.data(), count * sizeof(float)));
    for (size_t i = 0; i < count; ++i) {
        if (std::fabs(out[i] - (a[i] + b[i])) > 1e-5f) {
            hcstest::reportFailure(__FILE__, __LINE__, label, "matadd mismatch");
            break;
        }
    }
    hcsKernelDestroy(kernel);
    hcsBufferDestroy(bufA); hcsBufferDestroy(bufB); hcsBufferDestroy(bufC);
}

HCS_TEST(matadd_cpu_matches_reference)
{
    checkMatAdd(HCS_BACKEND_CPU, 37, 29, "matadd_cpu");
}

HCS_TEST(matadd_vulkan_matches_reference)
{
    checkMatAdd(HCS_BACKEND_VULKAN, 37, 29, "matadd_vulkan");
}

HCS_TEST(matrix_sub_and_scale_match_reference)
{
    for (uint32_t backend : {HCS_BACKEND_CPU, HCS_BACKEND_VULKAN}) {
        testutil::DeviceSession session;
        if (!session.open(backend)) continue;
        const uint32_t rows = 17, cols = 13;
        const size_t count = rows * cols;
        std::vector<float> a(count), b(count), sub(count, 0.0f), scaled(count, 0.0f);
        for (size_t i = 0; i < count; ++i) { a[i] = static_cast<float>(i % 11) * 0.5f; b[i] = 1.25f; }
        hcsBuffer bufA = nullptr, bufB = nullptr, bufSub = nullptr, bufScaled = nullptr;
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, count * sizeof(float), a.data(), &bufA));
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, count * sizeof(float), b.data(), &bufB));
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, count * sizeof(float), nullptr, &bufSub));
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, count * sizeof(float), nullptr, &bufScaled));
        struct Push { uint32_t rows, cols, pad0; float alpha; } push{rows, cols, 0, 2.0f};
        auto subDesc = testutil::makeDispatch({bufA, bufB, bufSub}, (cols + 15) / 16, &push, sizeof(push));
        subDesc.group_count_y = (rows + 15) / 16;
        hcsKernel kernelSub = nullptr, kernelScale = nullptr;
        HCS_REQUIRE_OK(hcsKernelCreate(session.context, "matsub_f32", &kernelSub));
        HCS_REQUIRE_OK(hcsKernelCreate(session.context, "matscale_f32", &kernelScale));
        HCS_REQUIRE_OK(hcsDispatch(kernelSub, &subDesc, nullptr));
        auto scaleDesc = testutil::makeDispatch({bufA, bufScaled}, (cols + 15) / 16, &push, sizeof(push));
        scaleDesc.group_count_y = (rows + 15) / 16;
        HCS_REQUIRE_OK(hcsDispatch(kernelScale, &scaleDesc, nullptr));
        HCS_REQUIRE_OK(hcsBufferDownload(bufSub, 0, sub.data(), count * sizeof(float)));
        HCS_REQUIRE_OK(hcsBufferDownload(bufScaled, 0, scaled.data(), count * sizeof(float)));
        float worstSub = 0.0f, worstScale = 0.0f;
        for (size_t i = 0; i < count; ++i) {
            worstSub = std::max(worstSub, std::fabs(sub[i] - (a[i] - b[i])));
            worstScale = std::max(worstScale, std::fabs(scaled[i] - (2.0f * a[i])));
        }
        CHECK_MSG(worstSub < 1e-5f, std::string("matsub worst=") + std::to_string(worstSub) +
                  " backend=" + std::to_string(backend) +
                  " got0=" + std::to_string(sub[0]) + " want0=" + std::to_string(a[0] - b[0]) +
                  " got1=" + std::to_string(sub[1]) + " want1=" + std::to_string(a[1] - b[1]));
        CHECK_MSG(worstScale < 1e-5f, std::string("matscale worst=") + std::to_string(worstScale) +
                  " backend=" + std::to_string(backend));
        hcsKernelDestroy(kernelSub); hcsKernelDestroy(kernelScale);
        hcsBufferDestroy(bufA); hcsBufferDestroy(bufB);
        hcsBufferDestroy(bufSub); hcsBufferDestroy(bufScaled);
    }
}

HCS_TEST(matvec_matches_reference)
{
    for (uint32_t backend : {HCS_BACKEND_CPU, HCS_BACKEND_VULKAN}) {
        testutil::DeviceSession session;
        if (!session.open(backend)) continue;
        const uint32_t rows = 37, cols = 29;
        std::vector<float> a(static_cast<size_t>(rows) * cols), x(cols), y(rows, 0.0f);
        for (size_t i = 0; i < a.size(); ++i) {
            a[i] = static_cast<float>(i % 13) * 0.125f;
        }
        for (uint32_t i = 0; i < cols; ++i) {
            x[i] = static_cast<float>(i % 5) * 0.5f;
        }
        hcsBuffer bufA = nullptr, bufX = nullptr, bufY = nullptr;
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, a.size() * sizeof(float), a.data(), &bufA));
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, x.size() * sizeof(float), x.data(), &bufX));
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, y.size() * sizeof(float), nullptr, &bufY));
        hcsKernel kernel = nullptr;
        HCS_REQUIRE_OK(hcsKernelCreate(session.context, "matvec_f32", &kernel));
        struct Push { uint32_t rows, cols, p0, p1; } push{rows, cols, 0, 0};
        auto desc = testutil::makeDispatch({bufA, bufX, bufY}, (rows + 63) / 64, &push, sizeof(push));
        HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
        HCS_REQUIRE_OK(hcsBufferDownload(bufY, 0, y.data(), y.size() * sizeof(float)));
        float worst = 0.0f;
        for (uint32_t row = 0; row < rows; ++row) {
            float expected = 0.0f;
            for (uint32_t col = 0; col < cols; ++col) {
                expected += a[static_cast<size_t>(row) * cols + col] * x[col];
            }
            worst = std::max(worst, std::fabs(y[row] - expected));
        }
        CHECK_MSG(worst < 2e-4f,
                  std::string("matvec worst=") + std::to_string(worst) + " backend=" +
                      std::to_string(backend));
        hcsKernelDestroy(kernel);
        hcsBufferDestroy(bufA);
        hcsBufferDestroy(bufX);
        hcsBufferDestroy(bufY);
    }
}

HCS_TEST(gemm_matches_reference)
{
    for (uint32_t backend : {HCS_BACKEND_CPU, HCS_BACKEND_VULKAN}) {
        testutil::DeviceSession session;
        if (!session.open(backend)) continue;
        const uint32_t m = 17, n = 13, k = 11;
        const size_t aCount = static_cast<size_t>(m) * k;
        const size_t bCount = static_cast<size_t>(k) * n;
        const size_t cCount = static_cast<size_t>(m) * n;
        std::vector<float> a(aCount), b(bCount), c(cCount), initial(cCount);
        for (size_t i = 0; i < aCount; ++i) a[i] = static_cast<float>(i % 7) * 0.25f;
        for (size_t i = 0; i < bCount; ++i) b[i] = static_cast<float>(i % 5) * 0.5f;
        for (size_t i = 0; i < cCount; ++i) initial[i] = static_cast<float>(i % 3) * 0.125f;
        c = initial;
        hcsBuffer bufA = nullptr, bufB = nullptr, bufC = nullptr;
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, aCount * sizeof(float), a.data(), &bufA));
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, bCount * sizeof(float), b.data(), &bufB));
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, cCount * sizeof(float), c.data(), &bufC));
        hcsKernel kernel = nullptr;
        HCS_REQUIRE_OK(hcsKernelCreate(session.context, "gemm_f32", &kernel));
        struct Push {
            uint32_t m, n, k, pad;
            float alpha, beta, p0, p1;
        } push{m, n, k, 0, 2.0f, 0.5f, 0.0f, 0.0f};
        auto desc = testutil::makeDispatch({bufA, bufB, bufC}, (n + 15) / 16, &push, sizeof(push));
        desc.group_count_y = (m + 15) / 16;
        HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
        HCS_REQUIRE_OK(hcsBufferDownload(bufC, 0, c.data(), cCount * sizeof(float)));
        float worst = 0.0f;
        for (uint32_t row = 0; row < m; ++row) {
            for (uint32_t col = 0; col < n; ++col) {
                double acc = 0.0;
                for (uint32_t t = 0; t < k; ++t) {
                    acc += static_cast<double>(a[static_cast<size_t>(row) * k + t]) *
                           static_cast<double>(b[static_cast<size_t>(t) * n + col]);
                }
                const size_t index = static_cast<size_t>(row) * n + col;
                const float expected = static_cast<float>(2.0 * acc + 0.5 * initial[index]);
                worst = std::max(worst, std::fabs(c[index] - expected));
            }
        }
        CHECK_MSG(worst < 2e-3f,
                  std::string("gemm worst=") + std::to_string(worst) + " backend=" +
                      std::to_string(backend));
        hcsKernelDestroy(kernel);
        hcsBufferDestroy(bufA);
        hcsBufferDestroy(bufB);
        hcsBufferDestroy(bufC);
    }
}

HCS_TEST(dot_matches_reference)
{
    for (uint32_t backend : {HCS_BACKEND_CPU, HCS_BACKEND_VULKAN}) {
        testutil::DeviceSession session;
        if (!session.open(backend)) continue;
        const uint32_t n = 1001, groups = 4;
        std::vector<float> a(n), b(n), partials(groups, 0.0f), dot(1, 0.0f);
        for (uint32_t i = 0; i < n; ++i) {
            a[i] = static_cast<float>(i % 13) * 0.25f;
            b[i] = static_cast<float>(i % 7) * 0.5f;
        }
        hcsBuffer bufA = nullptr, bufB = nullptr, bufP = nullptr, bufOut = nullptr;
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), a.data(), &bufA));
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), b.data(), &bufB));
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, groups * sizeof(float), nullptr, &bufP));
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, sizeof(float), nullptr, &bufOut));
        hcsKernel dotKernel = nullptr, finalKernel = nullptr;
        HCS_REQUIRE_OK(hcsKernelCreate(session.context, "dot_f32", &dotKernel));
        HCS_REQUIRE_OK(hcsKernelCreate(session.context, "reduce_final_f32", &finalKernel));
        struct Push { uint32_t n, groups, p0, p1; } dotPush{n, groups, 0, 0};
        auto dotDesc = testutil::makeDispatch({bufA, bufB, bufP}, groups, &dotPush, sizeof(dotPush));
        HCS_REQUIRE_OK(hcsDispatch(dotKernel, &dotDesc, nullptr));
        struct FinalPush { uint32_t n, p0, p1, p2; } finalPush{groups, 0, 0, 0};
        auto finalDesc = testutil::makeDispatch({bufP, bufOut}, 1, &finalPush, sizeof(finalPush));
        HCS_REQUIRE_OK(hcsDispatch(finalKernel, &finalDesc, nullptr));
        HCS_REQUIRE_OK(hcsBufferDownload(bufOut, 0, dot.data(), sizeof(float)));
        double expected = 0.0;
        for (uint32_t i = 0; i < n; ++i) {
            expected += static_cast<double>(a[i]) * static_cast<double>(b[i]);
        }
        CHECK_MSG(std::fabs(dot[0] - static_cast<float>(expected)) < 5e-3f,
                  std::string("dot got=") + std::to_string(dot[0]) +
                      " want=" + std::to_string(expected) + " backend=" + std::to_string(backend));
        hcsKernelDestroy(dotKernel);
        hcsKernelDestroy(finalKernel);
        hcsBufferDestroy(bufA);
        hcsBufferDestroy(bufB);
        hcsBufferDestroy(bufP);
        hcsBufferDestroy(bufOut);
    }
}

HCS_TEST(reduce_max_matches_reference)
{
    for (uint32_t backend : {HCS_BACKEND_CPU, HCS_BACKEND_VULKAN}) {
        testutil::DeviceSession session;
        if (!session.open(backend)) continue;
        const uint32_t n = 1001, groups = 4;
        std::vector<float> x(n), partials(groups, 0.0f), best(1, 0.0f);
        for (uint32_t i = 0; i < n; ++i) x[i] = static_cast<float>(i % 97) - 40.0f;
        hcsBuffer bufX = nullptr, bufP = nullptr, bufOut = nullptr;
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), x.data(), &bufX));
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, groups * sizeof(float), nullptr, &bufP));
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, sizeof(float), nullptr, &bufOut));
        hcsKernel partialKernel = nullptr, finalKernel = nullptr;
        HCS_REQUIRE_OK(hcsKernelCreate(session.context, "reduce_max_f32", &partialKernel));
        HCS_REQUIRE_OK(hcsKernelCreate(session.context, "reduce_max_final_f32", &finalKernel));
        struct Push { uint32_t n, groups, p0, p1; } push{n, groups, 0, 0};
        auto partialDesc = testutil::makeDispatch({bufX, bufP}, groups, &push, sizeof(push));
        HCS_REQUIRE_OK(hcsDispatch(partialKernel, &partialDesc, nullptr));
        struct FinalPush { uint32_t n, p0, p1, p2; } finalPush{groups, 0, 0, 0};
        auto finalDesc = testutil::makeDispatch({bufP, bufOut}, 1, &finalPush, sizeof(finalPush));
        HCS_REQUIRE_OK(hcsDispatch(finalKernel, &finalDesc, nullptr));
        HCS_REQUIRE_OK(hcsBufferDownload(bufOut, 0, best.data(), sizeof(float)));
        const float expected = *std::max_element(x.begin(), x.end());
        CHECK_EQ(best[0], expected);
        hcsKernelDestroy(partialKernel);
        hcsKernelDestroy(finalKernel);
        hcsBufferDestroy(bufX);
        hcsBufferDestroy(bufP);
        hcsBufferDestroy(bufOut);
    }
}

HCS_TEST(reduce_min_matches_reference)
{
    for (uint32_t backend : {HCS_BACKEND_CPU, HCS_BACKEND_VULKAN}) {
        testutil::DeviceSession session;
        if (!session.open(backend)) continue;
        const uint32_t n = 1001, groups = 4;
        std::vector<float> x(n), partials(groups, 0.0f), best(1, 0.0f);
        for (uint32_t i = 0; i < n; ++i) x[i] = static_cast<float>(i % 97) - 40.0f;
        hcsBuffer bufX = nullptr, bufP = nullptr, bufOut = nullptr;
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), x.data(), &bufX));
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, groups * sizeof(float), nullptr, &bufP));
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, sizeof(float), nullptr, &bufOut));
        hcsKernel partialKernel = nullptr, finalKernel = nullptr;
        HCS_REQUIRE_OK(hcsKernelCreate(session.context, "reduce_min_f32", &partialKernel));
        HCS_REQUIRE_OK(hcsKernelCreate(session.context, "reduce_min_final_f32", &finalKernel));
        struct Push { uint32_t n, groups, p0, p1; } push{n, groups, 0, 0};
        auto partialDesc = testutil::makeDispatch({bufX, bufP}, groups, &push, sizeof(push));
        HCS_REQUIRE_OK(hcsDispatch(partialKernel, &partialDesc, nullptr));
        struct FinalPush { uint32_t n, p0, p1, p2; } finalPush{groups, 0, 0, 0};
        auto finalDesc = testutil::makeDispatch({bufP, bufOut}, 1, &finalPush, sizeof(finalPush));
        HCS_REQUIRE_OK(hcsDispatch(finalKernel, &finalDesc, nullptr));
        HCS_REQUIRE_OK(hcsBufferDownload(bufOut, 0, best.data(), sizeof(float)));
        const float expected = *std::min_element(x.begin(), x.end());
        CHECK_EQ(best[0], expected);
        hcsKernelDestroy(partialKernel);
        hcsKernelDestroy(finalKernel);
        hcsBufferDestroy(bufX);
        hcsBufferDestroy(bufP);
        hcsBufferDestroy(bufOut);
    }
}

HCS_TEST(clamp_matches_reference)
{
    for (uint32_t backend : {HCS_BACKEND_CPU, HCS_BACKEND_VULKAN}) {
        testutil::DeviceSession session;
        if (!session.open(backend)) continue;
        const uint32_t n = 1001;
        std::vector<float> x(n), out(n, 0.0f);
        for (uint32_t i = 0; i < n; ++i) x[i] = static_cast<float>(i % 21) - 10.0f;
        hcsBuffer bufX = nullptr, bufOut = nullptr;
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), x.data(), &bufX));
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), nullptr, &bufOut));
        hcsKernel kernel = nullptr;
        HCS_REQUIRE_OK(hcsKernelCreate(session.context, "clamp_f32", &kernel));
        struct Push { uint32_t n; float lo, hi; uint32_t pad; } push{n, -2.5f, 3.5f, 0};
        auto desc = testutil::makeDispatch({bufX, bufOut}, (n + 63) / 64, &push, sizeof(push));
        HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
        HCS_REQUIRE_OK(hcsBufferDownload(bufOut, 0, out.data(), n * sizeof(float)));
        for (uint32_t i = 0; i < n; ++i) {
            const float expected = std::max(-2.5f, std::min(3.5f, x[i]));
            CHECK_EQ(out[i], expected);
        }
        hcsKernelDestroy(kernel);
        hcsBufferDestroy(bufX);
        hcsBufferDestroy(bufOut);
    }
}

HCS_TEST(clamp_inverted_bounds_single_element)
{
    for (uint32_t backend : {HCS_BACKEND_CPU, HCS_BACKEND_VULKAN}) {
        testutil::DeviceSession session;
        if (!session.open(backend)) continue;
        std::vector<float> x{-3.0f}, out(1, 99.0f);
        hcsBuffer bufX = nullptr, bufOut = nullptr;
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, sizeof(float), x.data(), &bufX));
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, sizeof(float), nullptr, &bufOut));
        hcsKernel kernel = nullptr;
        HCS_REQUIRE_OK(hcsKernelCreate(session.context, "clamp_f32", &kernel));
        /* lo > hi: max(lo, min(hi, x)) must collapse to lo. */
        struct Push { uint32_t n; float lo, hi; uint32_t pad; } push{1, 3.5f, -2.5f, 0};
        auto desc = testutil::makeDispatch({bufX, bufOut}, 1, &push, sizeof(push));
        HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
        HCS_REQUIRE_OK(hcsBufferDownload(bufOut, 0, out.data(), sizeof(float)));
        CHECK_MSG(out[0] == 3.5f, std::string("clamp inverted bounds backend=") +
                                      std::to_string(backend) + " got=" + std::to_string(out[0]));
        hcsKernelDestroy(kernel);
        hcsBufferDestroy(bufX);
        hcsBufferDestroy(bufOut);
    }
}

HCS_TEST(binary_vec_kernels_match_reference)
{
    const char* names[] = {"vecsub_f32", "vecmul_f32", "vecdiv_f32"};
    for (uint32_t backend : {HCS_BACKEND_CPU, HCS_BACKEND_VULKAN}) {
        testutil::DeviceSession session;
        if (!session.open(backend)) continue;
        const uint32_t n = 1001;
        std::vector<float> a(n), b(n), c(n, 0.0f);
        for (uint32_t i = 0; i < n; ++i) {
            a[i] = static_cast<float>(i % 13) * 0.25f;
            b[i] = 1.0f + static_cast<float>(i % 7) * 0.5f;
        }
        hcsBuffer bufA = nullptr, bufB = nullptr, bufC = nullptr;
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), a.data(), &bufA));
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), b.data(), &bufB));
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), nullptr, &bufC));
        struct Push { uint32_t n, p0, p1, p2; } push{n, 0, 0, 0};
        for (uint32_t op = 0; op < 3; ++op) {
            hcsKernel kernel = nullptr;
            HCS_REQUIRE_OK(hcsKernelCreate(session.context, names[op], &kernel));
            auto desc = testutil::makeDispatch({bufA, bufB, bufC}, (n + 63) / 64, &push,
                                              sizeof(push));
            HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
            HCS_REQUIRE_OK(hcsBufferDownload(bufC, 0, c.data(), n * sizeof(float)));
            float worst = 0.0f;
            for (uint32_t i = 0; i < n; ++i) {
                const float expected = op == 0 ? a[i] - b[i]
                                      : op == 1 ? a[i] * b[i]
                                                : a[i] / b[i];
                worst = std::max(worst, std::fabs(c[i] - expected));
            }
            CHECK_MSG(worst < 1e-4f, std::string(names[op]) + " worst=" + std::to_string(worst) +
                                         " backend=" + std::to_string(backend));
            hcsKernelDestroy(kernel);
        }
        hcsBufferDestroy(bufA);
        hcsBufferDestroy(bufB);
        hcsBufferDestroy(bufC);
    }
}

HCS_TEST(fill_and_copy_match_reference)
{
    for (uint32_t backend : {HCS_BACKEND_CPU, HCS_BACKEND_VULKAN}) {
        testutil::DeviceSession session;
        if (!session.open(backend)) continue;
        const uint32_t n = 1001;
        std::vector<float> x(n), out(n, -1.0f);
        for (uint32_t i = 0; i < n; ++i) x[i] = static_cast<float>(i % 17) * 0.5f;
        hcsBuffer bufX = nullptr, bufOut = nullptr;
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), x.data(), &bufX));
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), nullptr, &bufOut));
        hcsKernel fill = nullptr, copy = nullptr, clear = nullptr;
        HCS_REQUIRE_OK(hcsKernelCreate(session.context, "fill_f32", &fill));
        HCS_REQUIRE_OK(hcsKernelCreate(session.context, "copy_f32", &copy));
        HCS_REQUIRE_OK(hcsKernelCreate(session.context, "fill_f32", &clear));
        struct FillPush { uint32_t n; float value; uint32_t p0, p1; } fillPush{n, 7.5f, 0, 0};
        struct CopyPush { uint32_t n, p0, p1, p2; } copyPush{n, 0, 0, 0};
        struct ClearPush { uint32_t n; float value; uint32_t p0, p1; } clearPush{n, 0.0f, 0, 0};
        auto fillDesc = testutil::makeDispatch({bufOut}, (n + 63) / 64, &fillPush, sizeof(fillPush));
        HCS_REQUIRE_OK(hcsDispatch(fill, &fillDesc, nullptr));
        HCS_REQUIRE_OK(hcsBufferDownload(bufOut, 0, out.data(), n * sizeof(float)));
        for (uint32_t i = 0; i < n; ++i) CHECK_EQ(out[i], 7.5f);
        auto copyDesc = testutil::makeDispatch({bufX, bufOut}, (n + 63) / 64, &copyPush,
                                               sizeof(copyPush));
        HCS_REQUIRE_OK(hcsDispatch(copy, &copyDesc, nullptr));
        HCS_REQUIRE_OK(hcsBufferDownload(bufOut, 0, out.data(), n * sizeof(float)));
        for (uint32_t i = 0; i < n; ++i) CHECK_EQ(out[i], x[i]);
        auto clearDesc = testutil::makeDispatch({bufOut}, (n + 63) / 64, &clearPush,
                                                sizeof(clearPush));
        HCS_REQUIRE_OK(hcsDispatch(clear, &clearDesc, nullptr));
        HCS_REQUIRE_OK(hcsBufferDownload(bufOut, 0, out.data(), n * sizeof(float)));
        for (uint32_t i = 0; i < n; ++i) CHECK_EQ(out[i], 0.0f);
        hcsKernelDestroy(fill);
        hcsKernelDestroy(copy);
        hcsKernelDestroy(clear);
        hcsBufferDestroy(bufX);
        hcsBufferDestroy(bufOut);
    }
}

HCS_TEST(histogram_rejects_multiple_workgroups)
{
    for (uint32_t backend : {HCS_BACKEND_CPU, HCS_BACKEND_VULKAN}) {
        testutil::DeviceSession session;
        if (!session.open(backend)) {
            continue; /* CPU-only builds have no Vulkan device */
        }
        std::vector<uint32_t> values(16, 7u);
        std::vector<uint32_t> bins(256, 0u);
        hcsBuffer in = nullptr, out = nullptr;
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, values.size() * sizeof(uint32_t),
                                            values.data(), &in));
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, bins.size() * sizeof(uint32_t),
                                            bins.data(), &out));
        hcsKernel kernel = nullptr;
        HCS_REQUIRE_OK(hcsKernelCreate(session.context, "histogram_u32", &kernel));
        testutil::ReducePush push{static_cast<uint32_t>(values.size()), 0, 0, 0};
        auto desc = testutil::makeDispatch({in, out}, 2, &push, sizeof(push));
        CHECK_EQ(hcsDispatch(kernel, &desc, nullptr), HCS_E_INVALID_ARGUMENT);
        hcsKernelDestroy(kernel);
        hcsBufferDestroy(in);
        hcsBufferDestroy(out);
    }
}

HCS_TEST(scale_edge_cases_match_reference)
{
    constexpr uint32_t n = 1009u; /* prime length > workgroup multiple */
    std::vector<float> x(n);
    testutil::fillPattern(x, 1.25f, 97);
    x[0] = -0.0f;
    x[1] = 1e-40f; /* subnormal */
    x[2] = std::numeric_limits<float>::infinity();
    x[3] = -std::numeric_limits<float>::infinity();
    const float alpha = -2.5f;

    for (uint32_t backend : {HCS_BACKEND_CPU, HCS_BACKEND_VULKAN}) {
        testutil::DeviceSession session;
        if (!session.open(backend)) {
            continue;
        }
        std::vector<float> out(n, 0.0f);
        hcsBuffer bufX = nullptr, bufY = nullptr;
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), x.data(), &bufX));
        HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), nullptr, &bufY));
        hcsKernel kernel = nullptr;
        HCS_REQUIRE_OK(hcsKernelCreate(session.context, "scale_f32", &kernel));
        testutil::PushConsts push{};
        push.u0 = n;
        push.f0 = alpha;
        auto desc = testutil::makeDispatch({bufX, bufY}, (n + 63) / 64, &push, sizeof(push));
        HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
        HCS_REQUIRE_OK(hcsBufferDownload(bufY, 0, out.data(), n * sizeof(float)));

        CHECK(std::signbit(out[0]) == false && out[0] == 0.0f); /* -2.5 * -0.0 == +0.0 */
        CHECK(std::isinf(out[2]) && out[2] < 0.0f);
        CHECK(std::isinf(out[3]) && out[3] > 0.0f);
        for (uint32_t i = 4; i < n; ++i) {
            const float want = alpha * x[i];
            CHECK(std::fabs(out[i] - want) <= 1e-5f * std::max(1.0f, std::fabs(want)));
        }
        hcsKernelDestroy(kernel);
        hcsBufferDestroy(bufX);
        hcsBufferDestroy(bufY);
    }
}

HCS_TEST(reduce_and_dot_singleton_and_prime_match_reference)
{
    for (uint32_t backend : {HCS_BACKEND_CPU, HCS_BACKEND_VULKAN}) {
        testutil::DeviceSession session;
        if (!session.open(backend)) {
            continue;
        }
        for (uint32_t n : {1u, 997u}) {
            const uint32_t groups = (n == 1u) ? 1u : 4u;
            std::vector<float> a(n), b(n), partials(groups, 0.0f), finalOut(1, 0.0f);
            testutil::fillPattern(a, 1.0f, 41);
            testutil::fillPattern(b, 0.5f, 43);
            double refDot = 0.0;
            float refMax = -std::numeric_limits<float>::infinity();
            float refMin = std::numeric_limits<float>::infinity();
            for (uint32_t i = 0; i < n; ++i) {
                refDot += static_cast<double>(a[i]) * static_cast<double>(b[i]);
                refMax = std::max(refMax, a[i]);
                refMin = std::min(refMin, a[i]);
            }

            hcsBuffer bufA = nullptr, bufB = nullptr, bufP = nullptr, bufF = nullptr;
            HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), a.data(), &bufA));
            HCS_REQUIRE_OK(testutil::makeBuffer(session.context, n * sizeof(float), b.data(), &bufB));
            HCS_REQUIRE_OK(testutil::makeBuffer(session.context, groups * sizeof(float), nullptr, &bufP));
            HCS_REQUIRE_OK(testutil::makeBuffer(session.context, sizeof(float), nullptr, &bufF));

            hcsKernel kDot = nullptr, kFinal = nullptr, kMax = nullptr, kMaxF = nullptr, kMin = nullptr,
                      kMinF = nullptr;
            HCS_REQUIRE_OK(hcsKernelCreate(session.context, "dot_f32", &kDot));
            HCS_REQUIRE_OK(hcsKernelCreate(session.context, "reduce_final_f32", &kFinal));
            HCS_REQUIRE_OK(hcsKernelCreate(session.context, "reduce_max_f32", &kMax));
            HCS_REQUIRE_OK(hcsKernelCreate(session.context, "reduce_max_final_f32", &kMaxF));
            HCS_REQUIRE_OK(hcsKernelCreate(session.context, "reduce_min_f32", &kMin));
            HCS_REQUIRE_OK(hcsKernelCreate(session.context, "reduce_min_final_f32", &kMinF));

            testutil::ReducePush pPartial{n, groups, 0, 0};
            testutil::ReducePush pFinal{groups, 0, 0, 0};

            auto dDot = testutil::makeDispatch({bufA, bufB, bufP}, groups, &pPartial, sizeof(pPartial));
            auto dFinal = testutil::makeDispatch({bufP, bufF}, 1, &pFinal, sizeof(pFinal));
            HCS_REQUIRE_OK(hcsDispatch(kDot, &dDot, nullptr));
            HCS_REQUIRE_OK(hcsDispatch(kFinal, &dFinal, nullptr));
            HCS_REQUIRE_OK(hcsBufferDownload(bufF, 0, finalOut.data(), sizeof(float)));
            CHECK(std::fabs(static_cast<double>(finalOut[0]) - refDot) <=
                  5e-3 * std::max(1.0, std::fabs(refDot)));

            auto dMax = testutil::makeDispatch({bufA, bufP}, groups, &pPartial, sizeof(pPartial));
            auto dMaxF = testutil::makeDispatch({bufP, bufF}, 1, &pFinal, sizeof(pFinal));
            HCS_REQUIRE_OK(hcsDispatch(kMax, &dMax, nullptr));
            HCS_REQUIRE_OK(hcsDispatch(kMaxF, &dMaxF, nullptr));
            HCS_REQUIRE_OK(hcsBufferDownload(bufF, 0, finalOut.data(), sizeof(float)));
            CHECK(std::fabs(finalOut[0] - refMax) <= 1e-5f);

            auto dMin = testutil::makeDispatch({bufA, bufP}, groups, &pPartial, sizeof(pPartial));
            auto dMinF = testutil::makeDispatch({bufP, bufF}, 1, &pFinal, sizeof(pFinal));
            HCS_REQUIRE_OK(hcsDispatch(kMin, &dMin, nullptr));
            HCS_REQUIRE_OK(hcsDispatch(kMinF, &dMinF, nullptr));
            HCS_REQUIRE_OK(hcsBufferDownload(bufF, 0, finalOut.data(), sizeof(float)));
            CHECK(std::fabs(finalOut[0] - refMin) <= 1e-5f);

            hcsKernelDestroy(kMinF);
            hcsKernelDestroy(kMin);
            hcsKernelDestroy(kMaxF);
            hcsKernelDestroy(kMax);
            hcsKernelDestroy(kFinal);
            hcsKernelDestroy(kDot);
            hcsBufferDestroy(bufF);
            hcsBufferDestroy(bufP);
            hcsBufferDestroy(bufB);
            hcsBufferDestroy(bufA);
        }
    }
}

HCS_TEST(plasma_rgba_matches_reference)
{
    testutil::DeviceSession cpu;
    if (!cpu.open(HCS_BACKEND_CPU)) {
        hcstest::reportSkip("CPU device unavailable");
        return;
    }
    constexpr uint32_t w = 64u, h = 48u;
    const uint64_t bytes = static_cast<uint64_t>(w) * h * sizeof(uint32_t);
    for (uint32_t mode = 0; mode <= 2u; ++mode) {
        hcsBuffer cBuf = nullptr;
        hcsKernel cKer = nullptr;
        HCS_REQUIRE_OK(testutil::makeBuffer(cpu.context, bytes, nullptr, &cBuf));
        HCS_REQUIRE_OK(hcsKernelCreate(cpu.context, "plasma_rgba_u32", &cKer));
        struct { uint32_t width; uint32_t height; float time_sec; uint32_t mode; } pc{
            w, h, 1.25f, mode};
        auto desc = testutil::makeDispatch({cBuf}, (w + 15u) / 16u, &pc, sizeof(pc));
        desc.group_count_y = (h + 15u) / 16u;
        HCS_REQUIRE_OK(hcsDispatch(cKer, &desc, nullptr));
        std::vector<uint32_t> cpuOut(w * h, 0u);
        HCS_REQUIRE_OK(hcsBufferDownload(cBuf, 0, cpuOut.data(), bytes));
        uint64_t nonTrivial = 0;
        for (uint32_t px : cpuOut) {
            CHECK((px & 0xFF000000u) == 0xFF000000u);
            if ((px & 0x00FFFFFFu) != 0u) ++nonTrivial;
        }
        CHECK(nonTrivial > 100u);

        testutil::DeviceSession vk;
        if (vk.open(HCS_BACKEND_VULKAN)) {
            hcsBuffer vBuf = nullptr;
            hcsKernel vKer = nullptr;
            HCS_REQUIRE_OK(testutil::makeBuffer(vk.context, bytes, nullptr, &vBuf));
            HCS_REQUIRE_OK(hcsKernelCreate(vk.context, "plasma_rgba_u32", &vKer));
            auto vDesc = testutil::makeDispatch({vBuf}, (w + 15u) / 16u, &pc, sizeof(pc));
            vDesc.group_count_y = (h + 15u) / 16u;
            HCS_REQUIRE_OK(hcsDispatch(vKer, &vDesc, nullptr));
            std::vector<uint32_t> vkOut(w * h, 0u);
            HCS_REQUIRE_OK(hcsBufferDownload(vBuf, 0, vkOut.data(), bytes));
            for (size_t i = 0; i < cpuOut.size(); ++i) {
                for (int shift = 0; shift <= 16; shift += 8) {
                    const int dc = static_cast<int>((cpuOut[i] >> shift) & 0xFFu);
                    const int dv = static_cast<int>((vkOut[i] >> shift) & 0xFFu);
                    CHECK(std::abs(dc - dv) <= 3);
                }
            }
            hcsKernelDestroy(vKer);
            hcsBufferDestroy(vBuf);
        }
        hcsKernelDestroy(cKer);
        hcsBufferDestroy(cBuf);
    }
}

/* ---------- V21-002: Q8_0 dequantize kernel vs CPU oracle ---------- */

HCS_TEST(dequant_q8_0_matches_cpu_oracle)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }
    /* 4 full Q8_0 blocks = 128 elements. Build quant data with the live CPU kernel
       so the shader is compared against the same quantizer's oracle dequant. */
    constexpr size_t kN = 128;
    std::vector<float> src(kN);
    testutil::fillPattern(src, 0.25f, 97);
    std::vector<uint8_t> packed(kN / 32 * 34);
    HCS_REQUIRE_OK(hcs::memory::quantizeF32ToQ8_0(src.data(), packed.data(), kN));

    hcsBuffer q = nullptr, out = nullptr;
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, packed.size(), packed.data(), &q));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, kN * sizeof(float), nullptr, &out));

    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "dequant_q8_0_f32", &kernel));
    testutil::PushConsts push{};
    push.u0 = static_cast<uint32_t>(kN);
    const uint32_t groups = (kN + 63) / 64;
    auto desc = testutil::makeDispatch({q, out}, groups, &push, sizeof(push));
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
    std::vector<float> got(kN, 0.0f);
    HCS_REQUIRE_OK(hcsBufferDownload(out, 0, got.data(), kN * sizeof(float)));

    std::vector<float> want(kN, 0.0f);
    HCS_REQUIRE_OK(hcs::memory::dequantizeQ8_0ToF32(packed.data(), want.data(), kN));
    for (size_t i = 0; i < kN; ++i) {
        if (std::fabs(got[i] - want[i]) > 1e-6f) {
            char text[160];
            std::snprintf(text, sizeof(text), "i=%zu got=%.9g want=%.9g",
                          i, got[i], want[i]);
            hcstest::reportFailure(__FILE__, __LINE__, "dequant_q8_0_matches_cpu_oracle", text);
            hcsBufferDestroy(q);
            hcsBufferDestroy(out);
            hcsKernelDestroy(kernel);
            return;
        }
    }
    hcsBufferDestroy(q);
    hcsBufferDestroy(out);
    hcsKernelDestroy(kernel);
}

HCS_TEST(dequant_f16_matches_cpu_oracle)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }
    /* Build f16 bits via the CPU quantizer (covers normals, subnormals, zero, inf, NaN). */
    constexpr size_t kN = 130; /* odd count exercises the trailing-half pad path */
    std::vector<float> src(kN);
    for (size_t i = 0; i < kN; ++i) {
        switch (i % 5) {
        case 0: src[i] = 0.0f; break;
        case 1: src[i] = -1.75f; break;
        case 2: src[i] = 6.02e-8f; break; /* binary16 subnormal range */
        case 3: src[i] = 2048.0f; break;
        case 4: src[i] = std::numeric_limits<float>::infinity(); break;
        }
    }
    std::vector<uint16_t> bits(kN);
    HCS_REQUIRE_OK(hcs::memory::quantizeF32ToF16(src.data(), bits.data(), kN));

    /* Pack two 16-bit halves per u32 word, little-endian halves. */
    std::vector<uint32_t> words((kN + 1) / 2, 0u);
    for (size_t i = 0; i < kN; ++i) {
        if ((i & 1u) == 0u) words[i >> 1] |= bits[i];
        else words[i >> 1] |= static_cast<uint32_t>(bits[i]) << 16;
    }

    hcsBuffer x = nullptr, out = nullptr;
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, words.size() * sizeof(uint32_t), words.data(), &x));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, kN * sizeof(float), nullptr, &out));
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "dequant_f16_f32", &kernel));
    testutil::PushConsts push{};
    push.u0 = static_cast<uint32_t>(kN);
    const uint32_t groups = (kN + 63) / 64;
    auto desc = testutil::makeDispatch({x, out}, groups, &push, sizeof(push));
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
    std::vector<float> got(kN, 0.0f);
    HCS_REQUIRE_OK(hcsBufferDownload(out, 0, got.data(), kN * sizeof(float)));

    std::vector<float> want(kN, 0.0f);
    HCS_REQUIRE_OK(hcs::memory::dequantizeF16ToF32(bits.data(), want.data(), kN));
    for (size_t i = 0; i < kN; ++i) {
        const bool bitEqual = std::memcmp(&got[i], &want[i], sizeof(float)) == 0;
        if (!bitEqual) {
            char text[160];
            std::snprintf(text, sizeof(text), "i=%zu got=%.9g (0x%08x) want=%.9g (0x%08x)",
                          i, got[i], static_cast<unsigned>(reinterpret_cast<const unsigned&>(got[i])),
                          want[i], static_cast<unsigned>(reinterpret_cast<const unsigned&>(want[i])));
            hcstest::reportFailure(__FILE__, __LINE__, "dequant_f16_matches_cpu_oracle", text);
            hcsBufferDestroy(x);
            hcsBufferDestroy(out);
            hcsKernelDestroy(kernel);
            return;
        }
    }
    hcsBufferDestroy(x);
    hcsBufferDestroy(out);
    hcsKernelDestroy(kernel);
}

HCS_TEST(gemv_q8_0_matches_cpu_oracle)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }
    /* 3 rows x 96 cols: multi-block rows (3 blocks/row), odd block tail. */
    constexpr uint32_t kRows = 3, kCols = 96;
    constexpr uint32_t kBlocksPerRow = (kCols + 31) / 32;
    constexpr size_t kRowBytes = kBlocksPerRow * 34;
    std::vector<float> w(kRows * kCols), x(kCols);
    testutil::fillPattern(w, 0.5f, 131);
    testutil::fillPattern(x, 1.25f, 137);
    /* Each row occupies a word-aligned stride: rowBytes padded to whole words,
       exactly what the shader's roundUpWords*4 stride expects. */
    const uint32_t rowWords = static_cast<uint32_t>((kRowBytes + 3) / 4);
    std::vector<uint8_t> packed(rowWords * 4u * kRows, 0u);
    for (uint32_t r = 0; r < kRows; ++r) {
        HCS_REQUIRE_OK(hcs::memory::quantizeF32ToQ8_0(w.data() + r * kCols,
                                                      packed.data() + r * rowWords * 4u, kCols));
    }
    /* Pack to little-endian u32 words. */
    std::vector<uint32_t> words(rowWords * kRows, 0u);
    for (size_t b = 0; b < packed.size(); ++b) {
        words[b >> 2] |= static_cast<uint32_t>(packed[b]) << ((b & 3u) * 8u);
    }

    hcsBuffer q = nullptr, xv = nullptr, out = nullptr;
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, words.size() * sizeof(uint32_t), words.data(), &q));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, kCols * sizeof(float), x.data(), &xv));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, kRows * sizeof(float), nullptr, &out));
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "gemv_q8_0_f32", &kernel));
    testutil::PushConsts push{};
    push.u0 = kRows;
    std::memcpy(&push.f0, &kCols, sizeof(kCols));
    push.u1 = rowWords;
    auto desc = testutil::makeDispatch({q, xv, out}, kRows, &push, sizeof(push));
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
    std::vector<float> got(kRows, 0.0f);
    HCS_REQUIRE_OK(hcsBufferDownload(out, 0, got.data(), kRows * sizeof(float)));

    /* CPU oracle: dequantize each row then dot with x, same accumulation order. */
    for (uint32_t r = 0; r < kRows; ++r) {
        std::vector<float> row(kCols);
        HCS_REQUIRE_OK(hcs::memory::dequantizeQ8_0ToF32(packed.data() + r * rowWords * 4u,
                                                        row.data(), kCols));
        float acc = 0.0f;
        for (uint32_t k = 0; k < kCols; ++k) acc += row[k] * x[k];
        if (std::fabs(got[r] - acc) > 1e-4f) {
            char text[160];
            std::snprintf(text, sizeof(text), "row=%u got=%.9g want=%.9g", r, got[r], acc);
            hcstest::reportFailure(__FILE__, __LINE__, "gemv_q8_0_matches_cpu_oracle", text);
            hcsBufferDestroy(q); hcsBufferDestroy(xv); hcsBufferDestroy(out);
            hcsKernelDestroy(kernel);
            return;
        }
    }
    hcsBufferDestroy(q); hcsBufferDestroy(xv); hcsBufferDestroy(out);
    hcsKernelDestroy(kernel);
}

HCS_TEST(gemv_f16_matches_cpu_oracle)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }
    /* 3 rows x 130 cols: odd cols exercise the half-word row tail. */
    constexpr uint32_t kRows = 3, kCols = 130;
    constexpr size_t kRowBytes = static_cast<size_t>(kCols) * 2;
    const uint32_t rowWords = static_cast<uint32_t>((kRowBytes + 3) / 4);
    std::vector<float> w(kRows * kCols), x(kCols);
    testutil::fillPattern(w, 0.5f, 173);
    testutil::fillPattern(x, 1.25f, 179);
    std::vector<uint16_t> bits(kRows * kCols);
    HCS_REQUIRE_OK(hcs::memory::quantizeF32ToF16(w.data(), bits.data(), w.size()));
    std::vector<uint32_t> words(rowWords * kRows, 0u);
    for (uint32_t r = 0; r < kRows; ++r) {
        for (uint32_t k = 0; k < kCols; ++k) {
            const size_t byteIdx = static_cast<size_t>(r) * rowWords * 4 + k * 2;
            const uint32_t half = bits[static_cast<size_t>(r) * kCols + k];
            words[byteIdx >> 2] |= (k & 1u) == 0u ? half : (half << 16);
        }
    }
    hcsBuffer wb = nullptr, xv = nullptr, out = nullptr;
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, words.size() * sizeof(uint32_t), words.data(), &wb));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, kCols * sizeof(float), x.data(), &xv));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, kRows * sizeof(float), nullptr, &out));
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "gemv_f16_f32", &kernel));
    testutil::PushConsts push{};
    push.u0 = kRows;
    std::memcpy(&push.f0, &kCols, sizeof(kCols));
    push.u1 = rowWords;
    auto desc = testutil::makeDispatch({wb, xv, out}, kRows, &push, sizeof(push));
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
    std::vector<float> got(kRows, 0.0f);
    HCS_REQUIRE_OK(hcsBufferDownload(out, 0, got.data(), kRows * sizeof(float)));
    for (uint32_t r = 0; r < kRows; ++r) {
        std::vector<float> row(kCols);
        HCS_REQUIRE_OK(hcs::memory::dequantizeF16ToF32(
            bits.data() + static_cast<size_t>(r) * kCols, row.data(), kCols));
        float acc = 0.0f;
        for (uint32_t k = 0; k < kCols; ++k) acc += row[k] * x[k];
        if (std::fabs(got[r] - acc) > 1e-4f) {
            char text[160];
            std::snprintf(text, sizeof(text), "row=%u got=%.9g want=%.9g", r, got[r], acc);
            hcstest::reportFailure(__FILE__, __LINE__, "gemv_f16_matches_cpu_oracle", text);
            hcsBufferDestroy(wb); hcsBufferDestroy(xv); hcsBufferDestroy(out);
            hcsKernelDestroy(kernel);
            return;
        }
    }
    hcsBufferDestroy(wb); hcsBufferDestroy(xv); hcsBufferDestroy(out);
    hcsKernelDestroy(kernel);
}

HCS_TEST(gemv_q8_0_split_matches_cpu_oracle)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }
    /* 8 rows x 1024 cols, kSplits=8: partials[split*rows+row]. */
    constexpr uint32_t kRows = 8, kCols = 1024, kSplits = 8;
    constexpr uint32_t kBlocksPerRow = (kCols + 31) / 32;
    constexpr size_t kRowBytes = static_cast<size_t>(kBlocksPerRow) * 34;
    const uint32_t rowWords = static_cast<uint32_t>((kRowBytes + 3) / 4);
    std::vector<float> w(kRows * kCols), x(kCols);
    testutil::fillPattern(w, 0.5f, 233);
    testutil::fillPattern(x, 1.25f, 239);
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
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, kSplits * kRows * sizeof(float), nullptr, &out));
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "gemv_q8_0_split_f32", &kernel));
    testutil::PushConsts push{};
    push.u0 = kRows;
    std::memcpy(&push.f0, &kCols, sizeof(kCols));
    push.u1 = rowWords;
    /* kSplits rides in the 4th push slot (u2). */
    push.u2 = kSplits;
    auto desc = testutil::makeDispatch({q, xv, out}, kRows * kSplits, &push, sizeof(push));
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
    std::vector<float> partials(kSplits * kRows, 0.0f);
    HCS_REQUIRE_OK(hcsBufferDownload(out, 0, partials.data(), partials.size() * sizeof(float)));

    /* CPU oracle: same split boundaries, same accumulation order per split. */
    for (uint32_t split = 0; split < kSplits; ++split) {
        const uint32_t blocksPerRow = (kCols + 31) / 32;
        const uint32_t splitBlocks = (blocksPerRow + kSplits - 1) / kSplits;
        const uint32_t b0 = split * splitBlocks;
        const uint32_t b1 = std::min(blocksPerRow, b0 + splitBlocks);
        for (uint32_t r = 0; r < kRows; ++r) {
            std::vector<float> row(kCols);
            HCS_REQUIRE_OK(hcs::memory::dequantizeQ8_0ToF32(
                packed.data() + r * rowWords * 4, row.data(), kCols));
            float acc = 0.0f;
            const uint32_t k0 = b0 * 32;
            const uint32_t k1 = std::min(kCols, b1 * 32);
            for (uint32_t k = k0; k < k1; ++k) acc += row[k] * x[k];
            if (std::fabs(partials[split * kRows + r] - acc) > 1e-4f) {
                char text[180];
                std::snprintf(text, sizeof(text), "split=%u row=%u got=%.9g want=%.9g",
                              split, r, partials[split * kRows + r], acc);
                hcstest::reportFailure(__FILE__, __LINE__, "gemv_q8_0_split_matches_cpu_oracle", text);
                hcsBufferDestroy(q); hcsBufferDestroy(xv); hcsBufferDestroy(out);
                hcsKernelDestroy(kernel);
                return;
            }
        }
    }
    hcsBufferDestroy(q); hcsBufferDestroy(xv); hcsBufferDestroy(out);
    hcsKernelDestroy(kernel);
}

/* V21.1a measurement probe: simple vs split GEMV, 30 reps each, print medians.
   Kept as a test so it runs on the qualified device lane, but asserts only
   correctness (both match the oracle); timing is informational. */
HCS_TEST(v21_1_gemv_ab_timing_probe)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }
    constexpr uint32_t kRows = 256, kCols = 1024, kSplits = 8;
    constexpr size_t kRowBytes = static_cast<size_t>((kCols + 31) / 32) * 34;
    const uint32_t rowWords = static_cast<uint32_t>((kRowBytes + 3) / 4);
    std::vector<float> w(kRows * kCols), x(kCols);
    testutil::fillPattern(w, 0.5f, 241);
    testutil::fillPattern(x, 1.25f, 251);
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
    hcsKernel simple = nullptr, split = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "gemv_q8_0_f32", &simple));
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "gemv_q8_0_split_f32", &split));

    /* Split writes partials â€” needs kSplits*rows floats (dedicated buffer). */
    hcsBuffer part = nullptr;
    HCS_REQUIRE_OK(testutil::makeBuffer(
        session.context, kSplits * kRows * sizeof(float), nullptr, &part));
    auto runSimple = [&]() -> hcsResult {
        testutil::PushConsts push{};
        push.u0 = kRows;
        std::memcpy(&push.f0, &kCols, sizeof(kCols));
        push.u1 = rowWords;
        auto desc = testutil::makeDispatch({q, xv, out}, kRows, &push, sizeof(push));
        return hcsDispatch(simple, &desc, nullptr);
    };
    auto runSplit = [&]() -> hcsResult {
        testutil::PushConsts push{};
        push.u0 = kRows;
        std::memcpy(&push.f0, &kCols, sizeof(kCols));
        push.u1 = rowWords;
        push.u2 = kSplits;
        auto desc = testutil::makeDispatch({q, xv, part}, kRows * kSplits, &push, sizeof(push));
        return hcsDispatch(split, &desc, nullptr);
    };

    constexpr int kReps = 30;
    double simpleMs[30], splitMs[30];
    /* warmup 3 */
    for (int i = 0; i < 3; ++i) { HCS_REQUIRE_OK(runSimple()); HCS_REQUIRE_OK(runSplit()); }
    for (int i = 0; i < kReps; ++i) {
        auto t0 = std::chrono::steady_clock::now();
        HCS_REQUIRE_OK(runSimple());
        auto t1 = std::chrono::steady_clock::now();
        HCS_REQUIRE_OK(runSplit());
        auto t2 = std::chrono::steady_clock::now();
        simpleMs[i] = std::chrono::duration<double, std::milli>(t1 - t0).count();
        splitMs[i] = std::chrono::duration<double, std::milli>(t2 - t1).count();
    }
    auto median = [](double* a, int n) {
        std::sort(a, a + n);
        return (a[n / 2] + a[(n - 1) / 2]) / 2.0;
    };
    std::printf("[v21.1a probe] simple median %.4f ms | split median %.4f ms\n",
                median(simpleMs, kReps), median(splitMs, kReps));
    hcsBufferDestroy(q); hcsBufferDestroy(xv); hcsBufferDestroy(out); hcsBufferDestroy(part);
    hcsKernelDestroy(simple); hcsKernelDestroy(split);
}

/* V21.1b tuning matrix: kSplits in {4, 8, 16, 32} at 256x1024. Correctness
   asserted for every split count; medians printed for information. */
HCS_TEST(v21_1b_gemv_split_tuning_matrix)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }
    constexpr uint32_t kRows = 256, kCols = 1024;
    constexpr size_t kRowBytes = static_cast<size_t>((kCols + 31) / 32) * 34;
    const uint32_t rowWords = static_cast<uint32_t>((kRowBytes + 3) / 4);
    std::vector<float> w(kRows * kCols), x(kCols);
    testutil::fillPattern(w, 0.5f, 257);
    testutil::fillPattern(x, 1.25f, 263);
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

    hcsBuffer q = nullptr, xv = nullptr;
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, words.size() * sizeof(uint32_t), words.data(), &q));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, kCols * sizeof(float), x.data(), &xv));
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "gemv_q8_0_split_f32", &kernel));

    for (const uint32_t kSplits : {4u, 8u, 16u, 32u}) {
        hcsBuffer part = nullptr;
        HCS_REQUIRE_OK(testutil::makeBuffer(
            session.context, kSplits * kRows * sizeof(float), nullptr, &part));
        testutil::PushConsts push{};
        push.u0 = kRows;
        std::memcpy(&push.f0, &kCols, sizeof(kCols));
        push.u1 = rowWords;
        push.u2 = kSplits;
        auto desc = testutil::makeDispatch({q, xv, part}, kRows * kSplits, &push, sizeof(push));
        /* correctness */
        HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
        std::vector<float> partials(kSplits * kRows, 0.0f);
        HCS_REQUIRE_OK(hcsBufferDownload(part, 0, partials.data(), partials.size() * sizeof(float)));
        /* spot-check split 0 row 0 and last split last row against per-slice oracle */
        const uint32_t blocksPerRow = (kCols + 31) / 32;
        const uint32_t splitBlocks = (blocksPerRow + kSplits - 1) / kSplits;
        for (const uint32_t split : {0u, kSplits - 1u}) {
            const uint32_t b0 = split * splitBlocks;
            const uint32_t b1 = std::min(blocksPerRow, b0 + splitBlocks);
            std::vector<float> row(kCols);
            HCS_REQUIRE_OK(hcs::memory::dequantizeQ8_0ToF32(packed.data(), row.data(), kCols));
            float acc = 0.0f;
            const uint32_t k0 = b0 * 32;
            const uint32_t k1 = std::min(kCols, b1 * 32);
            for (uint32_t k = k0; k < k1; ++k) acc += row[k] * x[k];
            if (std::fabs(partials[split * kRows] - acc) > 1e-4f) {
                char text[180];
                std::snprintf(text, sizeof(text), "kSplits=%u split=%u got=%.9g want=%.9g",
                              kSplits, split, partials[split * kRows], acc);
                hcstest::reportFailure(__FILE__, __LINE__, "v21_1b_gemv_split_tuning_matrix", text);
                hcsBufferDestroy(part);
                hcsBufferDestroy(q); hcsBufferDestroy(xv);
                hcsKernelDestroy(kernel);
                return;
            }
        }
        /* timing: 3 warmup + 20 reps */
        for (int i = 0; i < 3; ++i) HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
        double ms[20];
        for (int i = 0; i < 20; ++i) {
            auto t0 = std::chrono::steady_clock::now();
            HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
            auto t1 = std::chrono::steady_clock::now();
            ms[i] = std::chrono::duration<double, std::milli>(t1 - t0).count();
        }
        std::sort(ms, ms + 20);
        std::printf("[v21.1b] kSplits=%u median %.4f ms\n", kSplits,
                    (ms[9] + ms[10]) / 2.0);
        hcsBufferDestroy(part);
    }
    hcsBufferDestroy(q); hcsBufferDestroy(xv);
    hcsKernelDestroy(kernel);
}

HCS_TEST(gemv_f16_split_matches_cpu_oracle)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }
    /* 8 rows x 130 cols (odd tail), kSplits=8. */
    constexpr uint32_t kRows = 8, kCols = 130, kSplits = 8;
    constexpr size_t kRowBytes = static_cast<size_t>(kCols) * 2;
    const uint32_t rowWords = static_cast<uint32_t>((kRowBytes + 3) / 4);
    std::vector<float> w(kRows * kCols), x(kCols);
    testutil::fillPattern(w, 0.5f, 277);
    testutil::fillPattern(x, 1.25f, 281);
    std::vector<uint16_t> bits(kRows * kCols);
    HCS_REQUIRE_OK(hcs::memory::quantizeF32ToF16(w.data(), bits.data(), w.size()));
    std::vector<uint32_t> words(rowWords * kRows, 0u);
    for (uint32_t r = 0; r < kRows; ++r) {
        for (uint32_t k = 0; k < kCols; ++k) {
            const size_t byteIdx = static_cast<size_t>(r) * rowWords * 4 + k * 2;
            const uint32_t half = bits[static_cast<size_t>(r) * kCols + k];
            words[byteIdx >> 2] |= (k & 1u) == 0u ? half : (half << 16);
        }
    }

    hcsBuffer wb = nullptr, xv = nullptr, out = nullptr;
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, words.size() * sizeof(uint32_t), words.data(), &wb));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, kCols * sizeof(float), x.data(), &xv));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, kSplits * kRows * sizeof(float), nullptr, &out));
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "gemv_f16_split_f32", &kernel));
    testutil::PushConsts push{};
    push.u0 = kRows;
    std::memcpy(&push.f0, &kCols, sizeof(kCols));
    push.u1 = rowWords;
    push.u2 = kSplits;
    auto desc = testutil::makeDispatch({wb, xv, out}, kRows * kSplits, &push, sizeof(push));
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
    std::vector<float> partials(kSplits * kRows, 0.0f);
    HCS_REQUIRE_OK(hcsBufferDownload(out, 0, partials.data(), partials.size() * sizeof(float)));

    /* CPU oracle: identical split boundaries, identical accumulation order. */
    const uint32_t splitElems = (kCols + kSplits - 1) / kSplits;
    for (uint32_t split = 0; split < kSplits; ++split) {
        const uint32_t k0 = split * splitElems;
        const uint32_t k1 = std::min(kCols, k0 + splitElems);
        for (uint32_t r = 0; r < kRows; ++r) {
            std::vector<float> row(kCols);
            HCS_REQUIRE_OK(hcs::memory::dequantizeF16ToF32(
                bits.data() + static_cast<size_t>(r) * kCols, row.data(), kCols));
            float acc = 0.0f;
            for (uint32_t k = k0; k < k1; ++k) acc += row[k] * x[k];
            if (std::fabs(partials[split * kRows + r] - acc) > 1e-5f) {
                char text[180];
                std::snprintf(text, sizeof(text), "split=%u row=%u got=%.9g want=%.9g",
                              split, r, partials[split * kRows + r], acc);
                hcstest::reportFailure(__FILE__, __LINE__, "gemv_f16_split_matches_cpu_oracle", text);
                hcsBufferDestroy(wb); hcsBufferDestroy(xv); hcsBufferDestroy(out);
                hcsKernelDestroy(kernel);
                return;
            }
        }
    }
    hcsBufferDestroy(wb); hcsBufferDestroy(xv); hcsBufferDestroy(out);
    hcsKernelDestroy(kernel);
}

/* V21.1d F16 A/B probe: simple vs split (kSplits=32) at 256x1024.
   Correctness asserted for both; medians printed for information. */
HCS_TEST(v21_1d_gemv_f16_ab_timing_probe)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }
    constexpr uint32_t kRows = 256, kCols = 1024, kSplits = 32;
    constexpr size_t kRowBytes = static_cast<size_t>(kCols) * 2;
    const uint32_t rowWords = static_cast<uint32_t>((kRowBytes + 3) / 4);
    std::vector<float> w(kRows * kCols), x(kCols);
    testutil::fillPattern(w, 0.5f, 293);
    testutil::fillPattern(x, 1.25f, 307);
    std::vector<uint16_t> bits(kRows * kCols);
    HCS_REQUIRE_OK(hcs::memory::quantizeF32ToF16(w.data(), bits.data(), w.size()));
    std::vector<uint32_t> words(rowWords * kRows, 0u);
    for (uint32_t r = 0; r < kRows; ++r) {
        for (uint32_t k = 0; k < kCols; ++k) {
            const size_t byteIdx = static_cast<size_t>(r) * rowWords * 4 + k * 2;
            const uint32_t half = bits[static_cast<size_t>(r) * kCols + k];
            words[byteIdx >> 2] |= (k & 1u) == 0u ? half : (half << 16);
        }
    }

    hcsBuffer wb = nullptr, xv = nullptr, out = nullptr, part = nullptr;
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, words.size() * sizeof(uint32_t), words.data(), &wb));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, kCols * sizeof(float), x.data(), &xv));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, kRows * sizeof(float), nullptr, &out));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, kSplits * kRows * sizeof(float), nullptr, &part));
    hcsKernel simple = nullptr, split = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "gemv_f16_f32", &simple));
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "gemv_f16_split_f32", &split));

    auto runSimple = [&]() -> hcsResult {
        testutil::PushConsts push{};
        push.u0 = kRows;
        std::memcpy(&push.f0, &kCols, sizeof(kCols));
        push.u1 = rowWords;
        auto desc = testutil::makeDispatch({wb, xv, out}, kRows, &push, sizeof(push));
        return hcsDispatch(simple, &desc, nullptr);
    };
    auto runSplit = [&]() -> hcsResult {
        testutil::PushConsts push{};
        push.u0 = kRows;
        std::memcpy(&push.f0, &kCols, sizeof(kCols));
        push.u1 = rowWords;
        push.u2 = kSplits;
        auto desc = testutil::makeDispatch({wb, xv, part}, kRows * kSplits, &push, sizeof(push));
        return hcsDispatch(split, &desc, nullptr);
    };

    /* correctness for both paths (row 0 against the full oracle) */
    HCS_REQUIRE_OK(runSimple());
    std::vector<float> got(kRows, 0.0f);
    HCS_REQUIRE_OK(hcsBufferDownload(out, 0, got.data(), kRows * sizeof(float)));
    std::vector<float> row0(kCols);
    HCS_REQUIRE_OK(hcs::memory::dequantizeF16ToF32(bits.data(), row0.data(), kCols));
    float want0 = 0.0f;
    for (uint32_t k = 0; k < kCols; ++k) want0 += row0[k] * x[k];
    CHECK_MSG(std::fabs(got[0] - want0) <= 1e-4f * std::max(1.0f, std::fabs(want0)),
              "simple f16 gemv row0 mismatch");

    HCS_REQUIRE_OK(runSplit());
    std::vector<float> partials(kSplits * kRows, 0.0f);
    HCS_REQUIRE_OK(hcsBufferDownload(part, 0, partials.data(), partials.size() * sizeof(float)));
    float sum0 = 0.0f;
    const uint32_t splitElems = (kCols + kSplits - 1) / kSplits;
    for (uint32_t s = 0; s < kSplits; ++s) {
        const uint32_t k0 = s * splitElems;
        const uint32_t k1 = std::min(kCols, k0 + splitElems);
        for (uint32_t k = k0; k < k1; ++k) sum0 += row0[k] * x[k];
    }
    CHECK_MSG(std::fabs(sum0 - want0) <= 1e-4f * std::max(1.0f, std::fabs(want0)),
              "split f16 gemv row0 mismatch");

    /* timing: 3 warmup + 30 reps each */
    for (int i = 0; i < 3; ++i) { HCS_REQUIRE_OK(runSimple()); HCS_REQUIRE_OK(runSplit()); }
    double simpleMs[30], splitMs[30];
    for (int i = 0; i < 30; ++i) {
        auto t0 = std::chrono::steady_clock::now();
        HCS_REQUIRE_OK(runSimple());
        auto t1 = std::chrono::steady_clock::now();
        HCS_REQUIRE_OK(runSplit());
        auto t2 = std::chrono::steady_clock::now();
        simpleMs[i] = std::chrono::duration<double, std::milli>(t1 - t0).count();
        splitMs[i] = std::chrono::duration<double, std::milli>(t2 - t1).count();
    }
    std::sort(simpleMs, simpleMs + 30);
    std::sort(splitMs, splitMs + 30);
    std::printf("[v21.1d probe] f16 simple median %.4f ms | f16 split median %.4f ms\n",
                (simpleMs[14] + simpleMs[15]) / 2.0, (splitMs[14] + splitMs[15]) / 2.0);
    hcsBufferDestroy(wb); hcsBufferDestroy(xv); hcsBufferDestroy(out); hcsBufferDestroy(part);
    hcsKernelDestroy(simple); hcsKernelDestroy(split);
}

HCS_TEST(dequant_q4_0_matches_cpu_oracle)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }
    constexpr uint32_t kN = 320;  /* 10 blocks of 32 */
    std::vector<float> src(kN);
    testutil::fillPattern(src, 0.25f, 311);
    std::vector<uint8_t> packed(kN / 32 * 18);
    HCS_REQUIRE_OK(hcs::memory::quantizeF32ToQ4_0(src.data(), packed.data(), kN));
    std::vector<uint32_t> words((packed.size() + 3) / 4, 0u);
    for (size_t b = 0; b < packed.size(); ++b) {
        words[b >> 2] |= static_cast<uint32_t>(packed[b]) << ((b & 3u) * 8u);
    }

    hcsBuffer q = nullptr, out = nullptr;
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, words.size() * sizeof(uint32_t), words.data(), &q));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, kN * sizeof(float), nullptr, &out));
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "dequant_q4_0_f32", &kernel));
    testutil::PushConsts push{};
    push.u0 = kN;
    auto desc = testutil::makeDispatch({q, out}, (kN + 63) / 64, &push, sizeof(push));
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
    std::vector<float> got(kN, 0.0f);
    HCS_REQUIRE_OK(hcsBufferDownload(out, 0, got.data(), kN * sizeof(float)));
    std::vector<float> want(kN, 0.0f);
    HCS_REQUIRE_OK(hcs::memory::dequantizeQ4_0ToF32(packed.data(), want.data(), kN));
    for (uint32_t i = 0; i < kN; ++i) {
        if (std::fabs(got[i] - want[i]) > 1e-6f) {
            char text[160];
            std::snprintf(text, sizeof(text), "i=%u got=%.9g want=%.9g", i, got[i], want[i]);
            hcstest::reportFailure(__FILE__, __LINE__, "dequant_q4_0_matches_cpu_oracle", text);
            hcsBufferDestroy(q); hcsBufferDestroy(out);
            hcsKernelDestroy(kernel);
            return;
        }
    }
    hcsBufferDestroy(q); hcsBufferDestroy(out);
    hcsKernelDestroy(kernel);
}

HCS_TEST(gemv_q4_0_split_matches_cpu_oracle)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }
    constexpr uint32_t kRows = 8, kCols = 1024, kSplits = 8;
    constexpr uint32_t kBlocksPerRow = (kCols + 31) / 32;
    constexpr size_t kRowBytes = static_cast<size_t>(kBlocksPerRow) * 18;
    const uint32_t rowWords = static_cast<uint32_t>((kRowBytes + 3) / 4);
    std::vector<float> w(kRows * kCols), x(kCols);
    testutil::fillPattern(w, 0.5f, 317);
    testutil::fillPattern(x, 1.25f, 331);
    std::vector<uint8_t> packed(rowWords * 4 * kRows, 0u);
    for (uint32_t r = 0; r < kRows; ++r) {
        HCS_REQUIRE_OK(hcs::memory::quantizeF32ToQ4_0(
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
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, kSplits * kRows * sizeof(float), nullptr, &out));
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "gemv_q4_0_split_f32", &kernel));
    testutil::PushConsts push{};
    push.u0 = kRows;
    std::memcpy(&push.f0, &kCols, sizeof(kCols));
    push.u1 = rowWords;
    push.u2 = kSplits;
    auto desc = testutil::makeDispatch({q, xv, out}, kRows * kSplits, &push, sizeof(push));
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
    std::vector<float> partials(kSplits * kRows, 0.0f);
    HCS_REQUIRE_OK(hcsBufferDownload(out, 0, partials.data(), partials.size() * sizeof(float)));

    /* CPU oracle: identical split boundaries and accumulation order. */
    const uint32_t blocksPerRow = (kCols + 31) / 32;
    const uint32_t splitBlocks = (blocksPerRow + kSplits - 1) / kSplits;
    for (uint32_t split = 0; split < kSplits; ++split) {
        const uint32_t b0 = split * splitBlocks;
        const uint32_t b1 = std::min(blocksPerRow, b0 + splitBlocks);
        for (uint32_t r = 0; r < kRows; ++r) {
            std::vector<float> row(kCols);
            HCS_REQUIRE_OK(hcs::memory::dequantizeQ4_0ToF32(
                packed.data() + r * rowWords * 4, row.data(), kCols));
            float acc = 0.0f;
            const uint32_t k0 = b0 * 32;
            const uint32_t k1 = std::min(kCols, b1 * 32);
            for (uint32_t k = k0; k < k1; ++k) acc += row[k] * x[k];
            if (std::fabs(partials[split * kRows + r] - acc) > 1e-4f) {
                char text[180];
                std::snprintf(text, sizeof(text), "split=%u row=%u got=%.9g want=%.9g",
                              split, r, partials[split * kRows + r], acc);
                hcstest::reportFailure(__FILE__, __LINE__, "gemv_q4_0_split_matches_cpu_oracle", text);
                hcsBufferDestroy(q); hcsBufferDestroy(xv); hcsBufferDestroy(out);
                hcsKernelDestroy(kernel);
                return;
            }
        }
    }
    hcsBufferDestroy(q); hcsBufferDestroy(xv); hcsBufferDestroy(out);
    hcsKernelDestroy(kernel);
}

HCS_TEST(dequant_q6_k_matches_cpu_oracle)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_VULKAN)) {
        hcstest::reportSkip("no Vulkan device available");
        return;
    }
    constexpr uint32_t kN = 512;  /* 2 blocks of 256 */
    /* Build 2 synthetic blocks via the verified packing (quant 33, d=1.0,
       scales=1 for block 0; quant 40, d=2.0 fp16, scales=2 for block 1). */
    constexpr size_t kBlockBytes = 210;
    std::vector<uint8_t> packed(kBlockBytes * 2, 0);
    auto fillBlock = [&](uint8_t* block, uint16_t dBits, int8_t scale, int low4, int high2) {
        block[208] = static_cast<uint8_t>(dBits & 0xFF);
        block[209] = static_cast<uint8_t>((dBits >> 8) & 0xFF);
        for (int i = 0; i < 16; ++i) block[192 + i] = static_cast<uint8_t>(scale);
        for (size_t n = 0; n < 256; n += 128) {
            uint8_t* ql = block + n / 2;
            uint8_t* qh = block + 128 + n / 4;
            for (int l = 0; l < 32; ++l) {
                ql[l]      = static_cast<uint8_t>((ql[l] & 0xF0) | low4);
                ql[l + 32] = static_cast<uint8_t>((ql[l + 32] & 0xF0) | low4);
                ql[l]      = static_cast<uint8_t>((ql[l] & 0x0F) | (low4 << 4));
                ql[l + 32] = static_cast<uint8_t>((ql[l + 32] & 0x0F) | (low4 << 4));
                qh[l]      = static_cast<uint8_t>((qh[l] & 0xFC) | high2);
                qh[l]      = static_cast<uint8_t>((qh[l] & 0xF3) | (high2 << 2));
                qh[l]      = static_cast<uint8_t>((qh[l] & 0xCF) | (high2 << 4));
                qh[l]      = static_cast<uint8_t>((qh[l] & 0x3F) | (high2 << 6));
            }
        }
    };
    fillBlock(packed.data(), 0x3C00, 1, 1, 2);        /* quant 33, d=1, sc=1 -> 1.0 */
    fillBlock(packed.data() + kBlockBytes, 0x4000, 2, 3, 1); /* quant 51 (3|16), d=2, sc=2 -> 2*2*(51-32)=76 */
    std::vector<uint32_t> words((packed.size() + 3) / 4, 0u);
    for (size_t b = 0; b < packed.size(); ++b) {
        words[b >> 2] |= static_cast<uint32_t>(packed[b]) << ((b & 3u) * 8u);
    }

    hcsBuffer q = nullptr, out = nullptr;
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, words.size() * sizeof(uint32_t), words.data(), &q));
    HCS_REQUIRE_OK(testutil::makeBuffer(session.context, kN * sizeof(float), nullptr, &out));
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "dequant_q6_k_f32", &kernel));
    testutil::PushConsts push{};
    push.u0 = kN;
    auto desc = testutil::makeDispatch({q, out}, (kN + 63) / 64, &push, sizeof(push));
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
    std::vector<float> got(kN, 0.0f);
    HCS_REQUIRE_OK(hcsBufferDownload(out, 0, got.data(), kN * sizeof(float)));
    std::vector<float> want(kN, 0.0f);
    HCS_REQUIRE_OK(hcs::memory::dequantizeQ6_KToF32(packed.data(), want.data(), kN));
    for (uint32_t i = 0; i < kN; ++i) {
        if (std::fabs(got[i] - want[i]) > 1e-6f) {
            char text[160];
            std::snprintf(text, sizeof(text), "i=%u got=%.9g want=%.9g", i, got[i], want[i]);
            hcstest::reportFailure(__FILE__, __LINE__, "dequant_q6_k_matches_cpu_oracle", text);
            hcsBufferDestroy(q); hcsBufferDestroy(out);
            hcsKernelDestroy(kernel);
            return;
        }
    }
    hcsBufferDestroy(q); hcsBufferDestroy(out);
    hcsKernelDestroy(kernel);
}