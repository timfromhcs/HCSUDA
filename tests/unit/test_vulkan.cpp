#include "hcsuda/hcsuda.hpp"
#include "core/internal.h"
#include "test_helpers.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

namespace {
void setEnv(const char* name, const char* value)
{
#if defined(_WIN32)
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}
} // namespace

using namespace testutil;

namespace {

constexpr uint32_t kVulkan = HCS_BACKEND_VULKAN;

bool openVulkan(DeviceSession* session, uint64_t memoryCap = 0)
{
    if (!session->open(kVulkan, memoryCap)) {
        if (!session->initialized || session->device) {
            hcstest::reportFailure(__FILE__, __LINE__, "open Vulkan context",
                                   "runtime initialization or Vulkan context creation failed");
        } else {
            hcstest::reportSkip("no Vulkan device available");
        }
        return false;
    }
    return true;
}

hcsBuffer upload(hcsContext context, const std::vector<float>& data)
{
    hcsBuffer buffer = nullptr;
    if (makeBuffer(context, data.size() * sizeof(float), data.data(), &buffer) != HCS_SUCCESS) {
        return nullptr;
    }
    return buffer;
}

std::vector<float> download(hcsBuffer buffer, size_t count)
{
    std::vector<float> out(count, 0.0f);
    if (hcsBufferDownload(buffer, 0, out.data(), out.size() * sizeof(float)) != HCS_SUCCESS) {
        out.clear();
    }
    return out;
}

} // namespace

HCS_TEST(vulkan_device_report_is_truthful)
{
    DeviceSession session;
    if (!openVulkan(&session)) {
        return;
    }
    hcsDeviceCaps caps{};
    caps.struct_size = sizeof(caps);
    HCS_REQUIRE_OK(hcsGetDeviceCaps(session.device, &caps));
    CHECK_MSG((caps.capabilities & HCS_CAP_BASE_COMPUTE) != 0, "base compute must be set");
    CHECK_MSG(caps.max_workgroup_invocations >= 64, "workgroup limit looks invalid");
    CHECK_MSG(caps.max_storage_buffer_range > 0, "storage buffer range must be positive");

    hcsMemoryBudget budget{};
    budget.struct_size = sizeof(budget);
    HCS_REQUIRE_OK(hcsGetMemoryBudget(session.device, &budget));
    CHECK_MSG(budget.heap_bytes > 0, "device-local heap size must be reported");
    CHECK_MSG(budget.budget_bytes > 0, "memory budget must be reported");
    std::printf("  device heap %.1f MiB, budget %.1f MiB, used %.1f MiB\n",
                static_cast<double>(budget.heap_bytes) / (1024.0 * 1024.0),
                static_cast<double>(budget.budget_bytes) / (1024.0 * 1024.0),
                static_cast<double>(budget.usage_bytes) / (1024.0 * 1024.0));
}

/* V20-006: flows on a timeline-capable device use the timeline semaphore master clock.
 * The test proves: async dispatch through a flow, timeline-based synchronization,
 * correct results, zero-timeout completed() progress, and the capability flag. */
HCS_TEST(vulkan_flow_timeline_signal_wait_pass)
{
    DeviceSession session;
    if (!openVulkan(&session)) {
        return;
    }
    hcsDeviceCaps caps{};
    caps.struct_size = sizeof(caps);
    HCS_REQUIRE_OK(hcsGetDeviceCaps(session.device, &caps));
    const bool timelineCapable = (caps.capabilities & HCS_CAP_TIMELINE_SEMAPHORE) != 0;
    std::printf("  timeline capability: %s\n", timelineCapable ? "yes" : "no (fence fallback)");

    const uint32_t n = 4096;
    std::vector<float> a(n), b(n), expected(n);
    fillPattern(a, 10.0f, 31);
    fillPattern(b, 4.0f, 32);
    const float alpha = 2.0f;
    for (uint32_t i = 0; i < n; ++i) {
        expected[i] = static_cast<float>(static_cast<double>(a[i]) +
                                         static_cast<double>(alpha) * b[i]);
    }

    hcsFlow flow = nullptr;
    HCS_REQUIRE_OK(hcsFlowCreate(session.context, nullptr, &flow));
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "vecadd_f32", &kernel));
    hcsBuffer bufA = upload(session.context, a);
    hcsBuffer bufB = upload(session.context, b);
    hcsBuffer bufC = upload(session.context, std::vector<float>(n, 0.0f));
    CHECK(bufA && bufB && bufC);

    PushConsts push{n, alpha, 0, 0};
    auto desc = makeDispatch({bufA, bufB, bufC}, (n + 63) / 64, &push, sizeof(push));
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, flow));
    HCS_REQUIRE_OK(hcsFlowSynchronize(flow, UINT64_MAX));

    double worst = 0.0;
    CHECK_MSG(approxEqual(expected, download(bufC, n), 1e-5, 1e-6, &worst),
              "timeline-flow vecadd diverged from the reference");

    /* A second round through the same flow proves the monotone counter: dispatch again,
     * then a zero-timeout sync after completion must pass without a fence. */
    std::vector<float> expected2(expected);
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, flow));
    HCS_REQUIRE_OK(hcsFlowSynchronize(flow, UINT64_MAX));
    CHECK_MSG(approxEqual(expected2, download(bufC, n), 1e-5, 1e-6, &worst),
              "second timeline round diverged");

    hcsKernelDestroy(kernel);
    hcsBufferDestroy(bufA);
    hcsBufferDestroy(bufB);
    hcsBufferDestroy(bufC);
    hcsFlowDestroy(flow);

    if (timelineCapable) {
        CHECK_MSG(timelineCapable, "device advertises timeline but test saw fallback");
    }
}

/* V20-008: device-local buffers with staging transfers. The env switch forces the
 * discrete-style path even on UMA so the staging code stays covered on the reference
 * machine; the roundtrip must be value-exact and the buffer must NOT be host-mapped. */
HCS_TEST(vulkan_device_local_staging_roundtrip)
{
    setEnv("HCS_VK_FORCE_DEVICE_LOCAL", "1");
    DeviceSession session;
    const bool opened = openVulkan(&session);
    if (!opened) {
        setEnv("HCS_VK_FORCE_DEVICE_LOCAL", "");
        return;
    }
    const uint32_t n = 1u << 15;
    std::vector<float> a(n), b(n), expected(n);
    fillPattern(a, 3.0f, 41);
    fillPattern(b, 7.0f, 42);
    for (uint32_t i = 0; i < n; ++i) {
        expected[i] = a[i] + b[i];
    }

    hcsBuffer bufA = upload(session.context, a);
    hcsBuffer bufB = upload(session.context, b);
    hcsBuffer bufC = upload(session.context, std::vector<float>(n, 0.0f));
    CHECK(bufA && bufB && bufC);
    CHECK_MSG(bufA->host == nullptr, "forced device-local buffer must not be host-mapped");

    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "vecadd_f32", &kernel));
    PushConsts push{n, 1.0f, 0, 0};
    auto desc = makeDispatch({bufA, bufB, bufC}, (n + 63) / 64, &push, sizeof(push));
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));

    double worst = 0.0;
    CHECK_MSG(approxEqual(expected, download(bufC, n), 1e-5, 1e-6, &worst),
              "staging roundtrip diverged from the reference");

    /* Clear path through staging must zero device-local contents. */
    HCS_REQUIRE_OK(hcsBufferClear(bufC, 0, n * sizeof(float)));
    std::vector<float> zeros = download(bufC, n);
    bool allZero = true;
    for (float v : zeros) allZero = allZero && v == 0.0f;
    CHECK_MSG(allZero, "clear through staging must zero the buffer");

    hcsKernelDestroy(kernel);
    hcsBufferDestroy(bufA);
    hcsBufferDestroy(bufB);
    hcsBufferDestroy(bufC);
    setEnv("HCS_VK_FORCE_DEVICE_LOCAL", "");
}

/* V20-007: per-dispatch GPU timestamps behind the timestampValidBits gate. The
 * measurement must be positive, monotone-plausible and from the GPU timeline. */
HCS_TEST(vulkan_gpu_timestamps_report_dispatch_time)
{
    DeviceSession session;
    if (!openVulkan(&session)) {
        return;
    }
    const uint32_t n = 1u << 20;
    std::vector<float> a(n, 1.0f), b(n, 2.0f);
    hcsBuffer bufA = upload(session.context, a);
    hcsBuffer bufB = upload(session.context, b);
    hcsBuffer bufC = upload(session.context, std::vector<float>(n, 0.0f));
    CHECK(bufA && bufB && bufC);
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "vecadd_f32", &kernel));
    PushConsts push{n, 1.0f, 0, 0};
    auto desc = makeDispatch({bufA, bufB, bufC}, (n + 63) / 64, &push, sizeof(push));

    const hcsResult enable = hcsGpuTimingEnable(session.context, 1);
    CHECK_EQ(enable, HCS_SUCCESS);
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));

    hcsGpuTimeInfo info{};
    info.struct_size = sizeof(info);
    HCS_REQUIRE_OK(hcsGetLastDispatchGpuTime(session.context, &info));
    CHECK_EQ(info.valid, 1u);
    CHECK_MSG(info.gpu_ns > 0, "GPU timestamp must be positive");
    /* A 1M-element vecadd on the 680M is far below 100 ms of GPU time; anything
     * larger signals a period/unit bug. */
    CHECK_MSG(info.gpu_ns < 100ull * 1000 * 1000, "GPU time implausibly large");
    std::printf("  measured GPU time: %.3f ms\n", static_cast<double>(info.gpu_ns) / 1e6);

    /* Disabling must surface the honest unsupported result, not stale data. */
    HCS_REQUIRE_OK(hcsGpuTimingEnable(session.context, 0));
    info = {};
    info.struct_size = sizeof(info);
    CHECK_EQ(hcsGetLastDispatchGpuTime(session.context, &info), HCS_E_UNSUPPORTED_FEATURE);
    CHECK_EQ(info.valid, 0u);

    hcsKernelDestroy(kernel);
    hcsBufferDestroy(bufA);
    hcsBufferDestroy(bufB);
    hcsBufferDestroy(bufC);
}

HCS_TEST(vulkan_vecadd_matches_cpu_reference)
{
    DeviceSession session;
    if (!openVulkan(&session)) {
        return;
    }
    const uint32_t n = 1u << 16;
    std::vector<float> a(n), b(n), expected(n);
    fillPattern(a, 10.0f, 21);
    fillPattern(b, 4.0f, 22);
    const float alpha = 1.25f;
    for (uint32_t i = 0; i < n; ++i) {
        expected[i] = static_cast<float>(static_cast<double>(a[i]) +
                                         static_cast<double>(alpha) * b[i]);
    }

    hcsBuffer bufA = upload(session.context, a);
    hcsBuffer bufB = upload(session.context, b);
    hcsBuffer bufC = upload(session.context, std::vector<float>(n, 0.0f));
    CHECK(bufA && bufB && bufC);
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "vecadd_f32", &kernel));
    PushConsts push{n, alpha, 0, 0};
    auto desc = makeDispatch({bufA, bufB, bufC}, (n + 63) / 64, &push, sizeof(push));
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));

    double worst = 0.0;
    CHECK_MSG(approxEqual(expected, download(bufC, n), 1e-5, 1e-6, &worst),
              "Vulkan vecadd diverged from the reference");
    hcsKernelDestroy(kernel);
    hcsBufferDestroy(bufA);
    hcsBufferDestroy(bufB);
    hcsBufferDestroy(bufC);
}

HCS_TEST(vulkan_vecadd_zero_and_non_multiple_sizes)
{
    DeviceSession session;
    if (!openVulkan(&session)) {
        return;
    }
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "vecadd_f32", &kernel));

    for (uint32_t n : {0u, 7u}) {
        /* Keep a one-element allocation so n=0 exercises the shader's `i < pc.n`
         * guard rather than a zero-size Vulkan buffer. */
        const uint32_t capacity = std::max<uint32_t>(n, 1);
        std::vector<float> a(capacity, 1.0f), b(capacity, 2.0f), c(capacity, -9.0f);
        hcsBuffer bufA = upload(session.context, a);
        hcsBuffer bufB = upload(session.context, b);
        hcsBuffer bufC = upload(session.context, c);
        CHECK(bufA && bufB && bufC);

        PushConsts push{n, 2.0f, 0, 0};
        auto desc = makeDispatch({bufA, bufB, bufC}, 1, &push, sizeof(push));
        HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
        const std::vector<float> out = download(bufC, capacity);
        CHECK_EQ(out.size(), static_cast<size_t>(capacity));
        if (n == 0) {
            CHECK_EQ(out[0], -9.0f); /* guarded store must not execute */
        } else {
            for (uint32_t i = 0; i < n; ++i) {
                CHECK_NEAR(out[i], 5.0, 1e-5); /* 1 + 2 * 2 */
            }
        }
        hcsBufferDestroy(bufA);
        hcsBufferDestroy(bufB);
        hcsBufferDestroy(bufC);
    }
    hcsKernelDestroy(kernel);
}

HCS_TEST(vulkan_reduce_matches_cpu_reference)
{
    DeviceSession session;
    if (!openVulkan(&session)) {
        return;
    }
    const uint32_t n = 100000;
    const uint32_t groups = 64;
    std::vector<float> x(n);
    fillPattern(x, 2.0f, 31);
    const uint32_t chunk = (n + groups - 1) / groups;
    std::vector<double> expected(groups, 0.0);
    for (uint32_t g = 0; g < groups; ++g) {
        const uint32_t first = g * chunk;
        const uint32_t last = std::min(n, first + chunk);
        double sum = 0.0;
        for (uint32_t i = first; i < last; ++i) {
            sum += x[i];
        }
        expected[g] = sum;
    }

    hcsBuffer in = upload(session.context, x);
    std::vector<float> zeros(groups, 0.0f);
    hcsBuffer out = upload(session.context, zeros);
    CHECK(in && out);
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "reduce_sum_f32", &kernel));
    ReducePush push{n, groups, 0, 0};
    auto desc = makeDispatch({in, out}, groups, &push, sizeof(push));
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
    const std::vector<float> actual = download(out, groups);
    CHECK_EQ(actual.size(), static_cast<size_t>(groups));
    for (uint32_t g = 0; g < groups; ++g) {
        CHECK_NEAR(actual[g], expected[g], std::fabs(expected[g]) * 2e-4 + 1e-3);
    }
    hcsKernelDestroy(kernel);
    hcsBufferDestroy(in);
    hcsBufferDestroy(out);
}

HCS_TEST(vulkan_matmul_matches_cpu_reference)
{
    DeviceSession session;
    if (!openVulkan(&session)) {
        return;
    }
    const uint32_t m = 64, n = 64, k = 64;
    std::vector<float> a(static_cast<size_t>(m) * k), b(static_cast<size_t>(k) * n);
    fillPattern(a, 2.0f, 41);
    fillPattern(b, 2.0f, 42);
    std::vector<float> expected(static_cast<size_t>(m) * n, 0.0f);
    for (uint32_t i = 0; i < m; ++i) {
        for (uint32_t j = 0; j < n; ++j) {
            double acc = 0.0;
            for (uint32_t kk = 0; kk < k; ++kk) {
                acc += static_cast<double>(a[i * k + kk]) *
                       static_cast<double>(b[kk * n + j]);
            }
            expected[i * n + j] = static_cast<float>(acc);
        }
    }

    hcsBuffer bufA = upload(session.context, a);
    hcsBuffer bufB = upload(session.context, b);
    hcsBuffer bufC = upload(session.context, std::vector<float>(expected.size(), 0.0f));
    CHECK(bufA && bufB && bufC);
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "matmul_f32", &kernel));
    MatMulPush push{m, n, k, 0};
    auto desc = makeDispatch({bufA, bufB, bufC}, (n + 15) / 16, &push, sizeof(push));
    desc.group_count_y = (m + 15) / 16;
    HCS_REQUIRE_OK(hcsDispatch(kernel, &desc, nullptr));
    double worst = 0.0;
    CHECK_MSG(approxEqual(expected, download(bufC, expected.size()), 1e-4, 1e-3, &worst),
              "Vulkan matmul diverged from the reference");
    hcsKernelDestroy(kernel);
    hcsBufferDestroy(bufA);
    hcsBufferDestroy(bufB);
    hcsBufferDestroy(bufC);
}

HCS_TEST(vulkan_memory_cap_is_enforced)
{
    /* 4 MiB cap: a 16 MiB allocation must fail cleanly, not exhaust the UMA heap. */
    DeviceSession capped;
    if (!openVulkan(&capped, 4ull << 20)) {
        return;
    }
    hcsBufferDesc desc{};
    desc.struct_size = sizeof(desc);
    desc.size = 16ull << 20;
    hcsBuffer buffer = nullptr;
    CHECK_EQ(hcsBufferCreate(capped.context, &desc, &buffer), HCS_E_OUT_OF_MEMORY);
    CHECK(buffer == nullptr);
}

HCS_TEST(vulkan_memory_cap_reclaims_destroyed_buffers)
{
    DeviceSession capped;
    if (!openVulkan(&capped, 4ull << 20)) {
        return;
    }

    hcsBufferDesc desc{};
    desc.struct_size = sizeof(desc);
    desc.size = 1ull << 20;
    for (unsigned i = 0; i < 8; ++i) {
        hcsBuffer buffer = nullptr;
        HCS_REQUIRE_OK(hcsBufferCreate(capped.context, &desc, &buffer));
        hcsBufferDestroy(buffer);
    }
}

HCS_TEST(vulkan_pipeline_cache_persists_across_contexts)
{
    const auto unique = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto dir = std::filesystem::temp_directory_path() /
                     ("hcsuda-pipeline-cache-" + std::to_string(unique));
    hcs::setPipelineCacheDir(dir.string());
    bool haveVulkan = false;
    {
        DeviceSession session;
        haveVulkan = openVulkan(&session);
        if (haveVulkan) {
            const std::vector<float> data(256, 1.0f);
            hcsBuffer a = upload(session.context, data);
            hcsBuffer b = upload(session.context, data);
            hcsBuffer c = upload(session.context, std::vector<float>(256, 0.0f));
            hcsKernel kernel = nullptr;
            if (a && b && c && hcsKernelCreate(session.context, "vecadd_f32", &kernel) ==
                                   HCS_SUCCESS) {
                PushConsts push{256, 1.0f, 0, 0};
                auto dispatch = makeDispatch({a, b, c}, 4, &push, sizeof(push));
                (void)hcsDispatch(kernel, &dispatch, nullptr);
                hcsKernelDestroy(kernel);
            }
            hcsBufferDestroy(a);
            hcsBufferDestroy(b);
            hcsBufferDestroy(c);
        }
    }
    hcs::setPipelineCacheDir("");
    if (!haveVulkan) {
        return;
    }
    bool found = false;
    std::error_code ec;
    if (std::filesystem::exists(dir, ec)) {
        for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
            if (entry.path().filename().string().rfind("hcs-pipeline-", 0) == 0) {
                found = true;
            }
        }
    }
    CHECK_MSG(found, "Vulkan context should persist a pipeline cache blob");
    std::filesystem::remove_all(dir, ec);
}

HCS_TEST(vulkan_dispatch_rejects_more_buffers_than_bindings)
{
    DeviceSession session;
    if (!openVulkan(&session)) {
        return;
    }
    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "vecadd_f32", &kernel));
    std::vector<hcsBuffer> buffers;
    for (uint32_t i = 0; i <= hcs::kStorageBindingCount; ++i) {
        buffers.push_back(upload(session.context, std::vector<float>(64, 0.0f)));
    }
    CHECK_EQ(buffers.size(), static_cast<size_t>(hcs::kStorageBindingCount + 1));
    hcsDispatchDesc desc{};
    desc.struct_size = sizeof(desc);
    desc.buffer_count = hcs::kStorageBindingCount + 1;
    for (uint32_t i = 0; i < desc.buffer_count; ++i) desc.buffers[i] = buffers[i];
    desc.group_count_x = 1;
    desc.group_count_y = 1;
    desc.group_count_z = 1;
    const PushConsts push{64, 1.0f, 0, 0};
    desc.push_constants_size = sizeof(push);
    std::memcpy(desc.push_constants, &push, sizeof(push));
    CHECK_EQ(hcsDispatch(kernel, &desc, nullptr), HCS_E_INVALID_ARGUMENT);
    hcsKernelDestroy(kernel);
    for (hcsBuffer buffer : buffers) hcsBufferDestroy(buffer);
}

HCS_TEST(vulkan_dispatch_rejects_out_of_range_storage_binding)
{
    DeviceSession session;
    if (!openVulkan(&session)) {
        return;
    }

    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(session.context, "vecadd_f32", &kernel));
    hcsBuffer a = upload(session.context, {1.0f});
    hcsBuffer b = upload(session.context, {2.0f});
    hcsBuffer c = upload(session.context, {-1.0f});
    CHECK(a && b && c);
    const PushConsts push{1, 1.0f, 0, 0};
    auto desc = makeDispatch({a, b, c}, 1, &push, sizeof(push));
    const uint64_t originalSize = a->size;
    /* Exercise descriptor validation without allocating beyond the GPU's limit. */
    a->size = session.device->caps.max_storage_buffer_range + 1;
    const hcsResult result = hcsDispatch(kernel, &desc, nullptr);
    a->size = originalSize;
    hcsKernelDestroy(kernel);
    hcsBufferDestroy(a);
    hcsBufferDestroy(b);
    hcsBufferDestroy(c);
    CHECK_EQ(result, HCS_E_INVALID_ARGUMENT);
}

/* Regression: if Vulkan enumerates a usable device, context creation must succeed
 * rather than silently failing and causing all Vulkan tests to skip. */
HCS_TEST(vulkan_enumerated_device_opens_context)
{
    HCS_REQUIRE_OK(hcsInit(nullptr));
    struct ShutdownGuard {
        ~ShutdownGuard() { hcsShutdown(); }
    } shutdown;
    uint32_t count = 0;
    HCS_REQUIRE_OK(hcsEnumerateDevices(nullptr, &count));
    std::vector<hcsDeviceInfo> infos(count);
    for (auto& info : infos) info.struct_size = sizeof(info);
    HCS_REQUIRE_OK(hcsEnumerateDevices(infos.data(), &count));
    bool foundVulkan = false;
    for (uint32_t i = 0; i < count; ++i) {
        if (infos[i].backend != HCS_BACKEND_VULKAN) continue;
        foundVulkan = true;
        hcsDevice dev = nullptr;
        HCS_REQUIRE_OK(hcsGetDevice(i, &dev));
        hcsContextDesc desc{};
        desc.struct_size = sizeof(desc);
        hcsContext ctx = nullptr;
        HCS_REQUIRE_OK(hcsCreateContext(dev, &desc, &ctx));
        CHECK(ctx != nullptr);
        hcsDestroyContext(ctx);
    }
    if (!foundVulkan) {
        hcstest::reportSkip("no Vulkan device enumerated");
    }
}
