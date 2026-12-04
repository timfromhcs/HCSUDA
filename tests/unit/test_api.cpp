#include "hcsuda/hcsuda.hpp"
#include "hcsuda/hcsuda_version.h"
#include "test_helpers.h"

#include <array>
#include <cstring>
#include <limits>
#include <string>
#include <thread>
#include <vector>

using namespace testutil;

HCS_TEST(api_enumerates_builtin_kernels)
{
    uint32_t count = 0;
    HCS_REQUIRE_OK(hcsEnumerateKernels(nullptr, &count));
    CHECK(count >= 25u);

    std::vector<hcsKernelInfo> info(count);
    for (auto& item : info) item.struct_size = sizeof(item);
    HCS_REQUIRE_OK(hcsEnumerateKernels(info.data(), &count));
    bool sawVecadd = false;
    for (const auto& item : info) {
        if (std::string(item.name) == "vecadd_f32") {
            sawVecadd = true;
            CHECK_EQ(item.local_size_x, 64u);
        }
    }
    CHECK(sawVecadd);

    hcsKernelInfo tooSmall{};
    tooSmall.struct_size = 1;
    uint32_t smallCount = 1;
    CHECK_EQ(hcsEnumerateKernels(&tooSmall, &smallCount), HCS_E_INVALID_ARGUMENT);

    std::array<hcsKernelInfo, 2> few{};
    for (auto& item : few) item.struct_size = sizeof(item);
    uint32_t fewCount = 2;
    CHECK_EQ(hcsEnumerateKernels(few.data(), &fewCount), HCS_E_INVALID_ARGUMENT);
    CHECK(fewCount >= 25u);
}

HCS_TEST(version_identity)
{
    CHECK_EQ(std::string(hcsGetVersionString()), std::string(HCS_VERSION_STRING));
    CHECK_EQ(hcsGetApiVersion(), 1u);
    CHECK(std::strcmp(hcsResultString(HCS_SUCCESS), "HCS_SUCCESS") == 0);
    CHECK(std::strcmp(hcsResultString(HCS_E_KERNEL_NOT_FOUND), "HCS_E_KERNEL_NOT_FOUND") == 0);
    CHECK(std::strcmp(hcsResultString(static_cast<hcsResult>(999)), "HCS_E_UNKNOWN") == 0);
}

HCS_TEST(init_requires_once)
{
    HCS_REQUIRE_OK(hcsInit(nullptr));
    CHECK_EQ(hcsInit(nullptr), HCS_E_ALREADY_INITIALIZED);
    HCS_REQUIRE_OK(hcsShutdown());
    /* A second shutdown is a no-op, not an error. */
    HCS_REQUIRE_OK(hcsShutdown());
}

HCS_TEST(enumerate_devices_reports_real_hardware)
{
    HCS_REQUIRE_OK(hcsInit(nullptr));
    uint32_t count = 0;
    HCS_REQUIRE_OK(hcsEnumerateDevices(nullptr, &count));
    CHECK_MSG(count >= 1, "at least the CPU backend must always be present");
    CHECK_MSG(count <= HCS_MAX_DEVICES, "device count exceeds the documented maximum");

    std::vector<hcsDeviceInfo> infos(count);
    HCS_REQUIRE_OK(hcsEnumerateDevices(infos.data(), &count));
    bool sawCpu = false;
    for (const auto& info : infos) {
        (void)info;
    }
    for (uint32_t i = 0; i < count; ++i) {
        const hcsDeviceInfo& info = infos[i];
        CHECK_MSG(info.name[0] != '\0', "device name must not be empty");
        CHECK_MSG(info.backend == HCS_BACKEND_CPU || info.backend == HCS_BACKEND_VULKAN,
                  "unexpected backend kind");
        CHECK_MSG(info.device_id != 0, "device id must be stable and non-zero");
        if (info.backend == HCS_BACKEND_CPU) {
            sawCpu = true;
        }
    }
    CHECK_MSG(sawCpu, "the CPU backend must always be enumerable");
    HCS_REQUIRE_OK(hcsShutdown());
}

HCS_TEST(invalid_arguments_are_rejected)
{
    HCS_REQUIRE_OK(hcsInit(nullptr));
    CHECK_EQ(hcsEnumerateDevices(nullptr, nullptr), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(hcsCreateContext(nullptr, nullptr, nullptr), HCS_E_INVALID_ARGUMENT);

    hcsDevice device = nullptr;
    HCS_REQUIRE_OK(hcsGetDevice(0, &device));
    CHECK_EQ(hcsGetDeviceCaps(nullptr, nullptr), HCS_E_INVALID_ARGUMENT);

    hcsDeviceCaps caps{};
    caps.struct_size = sizeof(caps);
    HCS_REQUIRE_OK(hcsGetDeviceCaps(device, &caps));
    CHECK_MSG((caps.capabilities & HCS_CAP_BASE_COMPUTE) != 0,
              "every device must support base compute");
    HCS_REQUIRE_OK(hcsShutdown());
}

HCS_TEST(kernel_lookup_is_strict)
{
    HCS_REQUIRE_OK(hcsInit(nullptr));
    hcsDevice device = nullptr;
    HCS_REQUIRE_OK(findDevice(HCS_BACKEND_CPU, &device));
    hcsContext context = nullptr;
    hcsContextDesc cdesc{};
    cdesc.struct_size = sizeof(cdesc);
    HCS_REQUIRE_OK(hcsCreateContext(device, &cdesc, &context));

    hcsKernel kernel = nullptr;
    CHECK_EQ(hcsKernelCreate(context, "does_not_exist", &kernel), HCS_E_KERNEL_NOT_FOUND);
    hcsErrorInfo info{};
    info.struct_size = sizeof(info);
    CHECK_EQ(hcsGetLastError(&info), HCS_E_KERNEL_NOT_FOUND);
    CHECK(std::strstr(info.message, "does_not_exist") != nullptr);
    CHECK(info.correlation_id[0] != '\0');

    HCS_REQUIRE_OK(hcsKernelCreate(context, "vecadd_f32", &kernel));
    CHECK(kernel != nullptr);
    hcsKernelDestroy(kernel);
    hcsDestroyContext(context);
    HCS_REQUIRE_OK(hcsShutdown());
}

HCS_TEST(buffer_bounds_are_checked)
{
    HCS_REQUIRE_OK(hcsInit(nullptr));
    hcsDevice device = nullptr;
    HCS_REQUIRE_OK(findDevice(HCS_BACKEND_CPU, &device));
    hcsContext context = nullptr;
    hcsContextDesc cdesc{};
    cdesc.struct_size = sizeof(cdesc);
    HCS_REQUIRE_OK(hcsCreateContext(device, &cdesc, &context));

    hcsBufferDesc bdesc{};
    bdesc.struct_size = sizeof(bdesc);
    bdesc.size = 64;
    hcsBuffer buffer = nullptr;
    HCS_REQUIRE_OK(hcsBufferCreate(context, &bdesc, &buffer));
    CHECK_EQ(hcsBufferSize(buffer), 64u);

    unsigned char data[64] = {};
    CHECK_EQ(hcsBufferUpload(buffer, 40, data, 32), HCS_E_INVALID_ARGUMENT);
    HCS_REQUIRE_OK(hcsBufferUpload(buffer, 32, data, 32));
    CHECK_EQ(hcsBufferDownload(buffer, 0, data, 65), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(hcsBufferClear(buffer, 60, 8), HCS_E_INVALID_ARGUMENT);

    hcsBufferDestroy(buffer);
    hcsDestroyContext(context);
    HCS_REQUIRE_OK(hcsShutdown());
}

HCS_TEST(buffer_zero_byte_and_overflow_ranges_are_bounded)
{
    HCS_REQUIRE_OK(hcsInit(nullptr));
    hcsDevice device = nullptr;
    HCS_REQUIRE_OK(findDevice(HCS_BACKEND_CPU, &device));
    hcsContext context = nullptr;
    hcsContextDesc cdesc{};
    cdesc.struct_size = sizeof(cdesc);
    HCS_REQUIRE_OK(hcsCreateContext(device, &cdesc, &context));

    hcsBufferDesc bdesc{};
    bdesc.struct_size = sizeof(bdesc);
    bdesc.size = 64;
    hcsBuffer buffer = nullptr;
    HCS_REQUIRE_OK(hcsBufferCreate(context, &bdesc, &buffer));

    unsigned char data[64] = {};
    const uint64_t huge = std::numeric_limits<uint64_t>::max();
    /* Empty ranges at the end of the buffer are valid no-ops. */
    HCS_REQUIRE_OK(hcsBufferUpload(buffer, 64, data, 0));
    HCS_REQUIRE_OK(hcsBufferDownload(buffer, 64, data, 0));
    HCS_REQUIRE_OK(hcsBufferClear(buffer, 64, 0));
    /* Neither offset nor size overflow may wrap into a valid range. */
    CHECK_EQ(hcsBufferUpload(buffer, 8, data, huge), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(hcsBufferUpload(buffer, huge, data, 4), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(hcsBufferDownload(buffer, 8, data, huge - 7), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(hcsBufferDownload(buffer, huge - 2, data, 4), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(hcsBufferClear(buffer, 8, huge), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(hcsBufferClear(buffer, huge, 1), HCS_E_INVALID_ARGUMENT);

    hcsBufferDestroy(buffer);
    hcsDestroyContext(context);
    HCS_REQUIRE_OK(hcsShutdown());
}

HCS_TEST(dispatch_requires_matching_context)
{
    HCS_REQUIRE_OK(hcsInit(nullptr));
    hcsDevice device = nullptr;
    HCS_REQUIRE_OK(findDevice(HCS_BACKEND_CPU, &device));
    hcsContext context = nullptr;
    hcsContextDesc cdesc{};
    cdesc.struct_size = sizeof(cdesc);
    HCS_REQUIRE_OK(hcsCreateContext(device, &cdesc, &context));

    hcsKernel kernel = nullptr;
    HCS_REQUIRE_OK(hcsKernelCreate(context, "vecadd_f32", &kernel));
    hcsDispatchDesc desc{};
    desc.struct_size = sizeof(desc);
    desc.group_count_x = 1;
    CHECK_EQ(hcsDispatch(kernel, &desc, nullptr), HCS_E_INVALID_ARGUMENT);

    hcsDispatchDesc bad = desc;
    bad.struct_size = 12;
    CHECK_EQ(hcsDispatch(kernel, &bad, nullptr), HCS_E_INVALID_ARGUMENT);

    hcsDispatchDesc noGroups = desc;
    noGroups.group_count_x = 0;
    CHECK_EQ(hcsDispatch(kernel, &noGroups, nullptr), HCS_E_INVALID_ARGUMENT);

    hcsKernelDestroy(kernel);
    hcsDestroyContext(context);
    HCS_REQUIRE_OK(hcsShutdown());
}

HCS_TEST(abi_null_handles_and_struct_sizes_fail_closed)
{
    /* Null destroys must be safe no-ops even before init. */
    hcsDestroyContext(nullptr);
    hcsBufferDestroy(nullptr);
    hcsFlowDestroy(nullptr);
    hcsKernelDestroy(nullptr);
    hcsProgramDestroy(nullptr);
    hcsGraphDestroy(nullptr);
    hcsEventDestroy(nullptr);

    HCS_REQUIRE_OK(hcsInit(nullptr));
    hcsDevice device = nullptr;
    HCS_REQUIRE_OK(findDevice(HCS_BACKEND_CPU, &device));

    hcsDeviceCaps caps{};
    caps.struct_size = 1;
    CHECK_EQ(hcsGetDeviceCaps(device, &caps), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(hcsGetDeviceCaps(nullptr, &caps), HCS_E_INVALID_ARGUMENT);

    hcsMemoryBudget budget{};
    budget.struct_size = 1;
    CHECK_EQ(hcsGetMemoryBudget(device, &budget), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(hcsGetMemoryBudget(nullptr, &budget), HCS_E_INVALID_ARGUMENT);

    hcsContext context = nullptr;
    hcsContextDesc cdesc{};
    cdesc.struct_size = 1;
    CHECK_EQ(hcsCreateContext(device, &cdesc, &context), HCS_E_INVALID_ARGUMENT);
    cdesc.struct_size = sizeof(cdesc);
    HCS_REQUIRE_OK(hcsCreateContext(device, &cdesc, &context));

    hcsBufferDesc bdesc{};
    bdesc.struct_size = 1;
    bdesc.size = 64;
    hcsBuffer buf = nullptr;
    CHECK_EQ(hcsBufferCreate(context, &bdesc, &buf), HCS_E_INVALID_ARGUMENT);

    hcsFlowDesc fdesc{};
    fdesc.struct_size = 1;
    hcsFlow flow = nullptr;
    CHECK_EQ(hcsFlowCreate(context, &fdesc, &flow), HCS_E_INVALID_ARGUMENT);

    hcsGraph graph = nullptr;
    HCS_REQUIRE_OK(hcsGraphCreate(context, &graph));
    hcsGraphNodeDesc gnode{};
    gnode.struct_size = 1;
    CHECK_EQ(hcsGraphAddNode(graph, &gnode), HCS_E_INVALID_ARGUMENT);
    hcsGraphDestroy(graph);

    hcsDestroyContext(context);
    HCS_REQUIRE_OK(hcsShutdown());
}

HCS_TEST(concurrent_cpu_contexts_and_thread_local_errors_are_isolated)
{
    HCS_REQUIRE_OK(hcsInit(nullptr));
    hcsDevice device = nullptr;
    HCS_REQUIRE_OK(findDevice(HCS_BACKEND_CPU, &device));

    std::vector<std::thread> workers;
    std::array<bool, 4> ok{};
    for (size_t tid = 0; tid < 4; ++tid) {
        workers.emplace_back([&, tid]() {
            hcsContext ctx = nullptr;
            hcsContextDesc cdesc{};
            cdesc.struct_size = sizeof(cdesc);
            if (hcsCreateContext(device, &cdesc, &ctx) != HCS_SUCCESS) return;

            /* Trigger a thread-local error intentionally and confirm isolation. */
            hcsKernel bad = nullptr;
            if (hcsKernelCreate(ctx, "missing_kernel_probe", &bad) != HCS_E_KERNEL_NOT_FOUND) {
                hcsDestroyContext(ctx);
                return;
            }
            hcsErrorInfo err{};
            err.struct_size = sizeof(err);
            if (hcsGetLastError(&err) != HCS_E_KERNEL_NOT_FOUND) {
                hcsDestroyContext(ctx);
                return;
            }

            hcsKernel kernel = nullptr;
            if (hcsKernelCreate(ctx, "scale_f32", &kernel) != HCS_SUCCESS) {
                hcsDestroyContext(ctx);
                return;
            }
            const uint32_t count = 64;
            hcsBufferDesc bdesc{};
            bdesc.struct_size = sizeof(bdesc);
            bdesc.size = count * sizeof(float);
            hcsBuffer inBuf = nullptr;
            hcsBuffer outBuf = nullptr;
            if (hcsBufferCreate(ctx, &bdesc, &inBuf) != HCS_SUCCESS ||
                hcsBufferCreate(ctx, &bdesc, &outBuf) != HCS_SUCCESS) {
                hcsKernelDestroy(kernel);
                hcsDestroyContext(ctx);
                return;
            }
            std::vector<float> src(count, static_cast<float>(tid + 1));
            std::vector<float> dst(count, 0.0f);
            hcsBufferUpload(inBuf, 0, src.data(), bdesc.size);
            struct ScalePC { uint32_t count; float alpha; } pc{count, 3.0f};
            hcsDispatchDesc ddesc{};
            ddesc.struct_size = sizeof(ddesc);
            ddesc.group_count_x = 1;
            ddesc.group_count_y = 1;
            ddesc.group_count_z = 1;
            ddesc.buffers[0] = inBuf;
            ddesc.buffers[1] = outBuf;
            ddesc.buffer_count = 2;
            ddesc.push_constants_size = sizeof(pc);
            std::memcpy(ddesc.push_constants, &pc, sizeof(pc));
            if (hcsDispatch(kernel, &ddesc, nullptr) == HCS_SUCCESS &&
                hcsBufferDownload(outBuf, 0, dst.data(), bdesc.size) == HCS_SUCCESS) {
                ok[tid] = (dst[0] == static_cast<float>((tid + 1) * 3)) &&
                          (dst[count - 1] == static_cast<float>((tid + 1) * 3));
            }
            hcsBufferDestroy(outBuf);
            hcsBufferDestroy(inBuf);
            hcsKernelDestroy(kernel);
            hcsDestroyContext(ctx);
        });
    }
    for (auto& w : workers) w.join();
    HCS_REQUIRE_OK(hcsShutdown());
    for (bool pass : ok) CHECK(pass);
}
