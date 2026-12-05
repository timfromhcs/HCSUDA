/*
 * Pure C11 ABI smoke consumer for HCSUDA public C headers.
 * Must compile cleanly with strict C11 and link only against public headers.
 */

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hcsuda/hcsuda.h"
#include "hcsuda/hcsuda_errors.h"
#include "hcsuda/hcsuda_types.h"
#include "hcsuda/hcsuda_version.h"

#define C_CHECK(cond, msg)                                                     \
    do {                                                                       \
        if (!(cond)) {                                                         \
            fprintf(stderr, "C_ABI_SMOKE_FAIL %s:%d: %s\n", __FILE__,          \
                    __LINE__, (msg));                                          \
            return 1;                                                          \
        }                                                                      \
    } while (0)

#define C_CHECK_OK(expr, msg)                                                  \
    do {                                                                       \
        hcsResult _r = (expr);                                                 \
        if (_r != HCS_SUCCESS) {                                               \
            fprintf(stderr, "C_ABI_SMOKE_FAIL %s:%d: %s (got %s)\n",           \
                    __FILE__, __LINE__, (msg), hcsResultString(_r));           \
            return 1;                                                          \
        }                                                                      \
    } while (0)

typedef struct PushVecAdd {
    uint32_t n;
    float alpha;
    uint32_t pad0;
    uint32_t pad1;
} PushVecAdd;

int main(void)
{
    /* Version & string helpers */
    C_CHECK(hcsGetApiVersion() == HCS_API_VERSION, "API version mismatch");
    C_CHECK(strcmp(hcsGetVersionString(), HCS_VERSION_STRING) == 0,
            "version string mismatch");
    C_CHECK(hcsResultString(HCS_SUCCESS) != NULL, "result string null");
    C_CHECK(hcsBackendName(HCS_BACKEND_CPU) != NULL, "backend name null");
    C_CHECK(hcsDeviceKindName(HCS_DEVICE_KIND_CPU) != NULL, "device kind null");

    /* Error struct_size rejection */
    hcsErrorInfo bad_err;
    memset(&bad_err, 0, sizeof(bad_err));
    bad_err.struct_size = 4u;
    C_CHECK(hcsGetLastError(&bad_err) == HCS_E_INVALID_ARGUMENT,
            "hcsGetLastError must reject small struct_size");

    /* Init struct_size rejection, then clean init */
    hcsInitDesc bad_init;
    memset(&bad_init, 0, sizeof(bad_init));
    bad_init.struct_size = 4u;
    C_CHECK(hcsInit(&bad_init) == HCS_E_INVALID_ARGUMENT,
            "hcsInit must reject bad struct_size");

    hcsErrorInfo err;
    memset(&err, 0, sizeof(err));
    err.struct_size = sizeof(err);
    C_CHECK(hcsGetLastError(&err) == HCS_E_INVALID_ARGUMENT,
            "hcsGetLastError should report previous error");
    C_CHECK(err.correlation_id[0] != '\0', "correlation_id must be populated");

    hcsInitDesc init_desc;
    memset(&init_desc, 0, sizeof(init_desc));
    init_desc.struct_size = sizeof(init_desc);
    init_desc.app_name = "hcs_c_abi_smoke";
    init_desc.app_version = 1u;
    C_CHECK_OK(hcsInit(&init_desc), "hcsInit");

    /* Device enumeration & capability queries (select CPU device deterministically) */
    uint32_t dev_count = 0;
    C_CHECK_OK(hcsEnumerateDevices(NULL, &dev_count), "enumerate count");
    C_CHECK(dev_count >= 1u && dev_count <= HCS_MAX_DEVICES, "invalid device count");

    hcsDeviceInfo infos[HCS_MAX_DEVICES];
    memset(infos, 0, sizeof(infos));
    uint32_t cap_count = HCS_MAX_DEVICES;
    C_CHECK_OK(hcsEnumerateDevices(infos, &cap_count), "enumerate infos");

    uint32_t cpu_idx = UINT32_MAX;
    for (uint32_t i = 0; i < cap_count; ++i) {
        if (infos[i].backend == HCS_BACKEND_CPU) {
            cpu_idx = i;
            break;
        }
    }
    C_CHECK(cpu_idx != UINT32_MAX, "CPU device must exist");

    hcsDevice dev = NULL;
    C_CHECK_OK(hcsGetDevice(cpu_idx, &dev), "hcsGetDevice");

    hcsDeviceCaps caps;
    memset(&caps, 0, sizeof(caps));
    caps.struct_size = 4u;
    C_CHECK(hcsGetDeviceCaps(dev, &caps) == HCS_E_INVALID_ARGUMENT,
            "caps small struct_size");
    caps.struct_size = sizeof(caps);
    C_CHECK_OK(hcsGetDeviceCaps(dev, &caps), "hcsGetDeviceCaps");
    C_CHECK((caps.capabilities & HCS_CAP_BASE_COMPUTE) != 0u,
            "CPU must expose base compute");

    hcsMemoryBudget budget;
    memset(&budget, 0, sizeof(budget));
    budget.struct_size = 4u;
    C_CHECK(hcsGetMemoryBudget(dev, &budget) == HCS_E_INVALID_ARGUMENT,
            "budget small struct_size");
    budget.struct_size = sizeof(budget);
    C_CHECK_OK(hcsGetMemoryBudget(dev, &budget), "hcsGetMemoryBudget");

    /* Context lifecycle & struct_size check */
    hcsContextDesc bad_ctx;
    memset(&bad_ctx, 0, sizeof(bad_ctx));
    bad_ctx.struct_size = 4u;
    hcsContext ctx = NULL;
    C_CHECK(hcsCreateContext(dev, &bad_ctx, &ctx) == HCS_E_INVALID_ARGUMENT,
            "context bad struct_size");

    hcsContextDesc ctx_desc;
    memset(&ctx_desc, 0, sizeof(ctx_desc));
    ctx_desc.struct_size = sizeof(ctx_desc);
    C_CHECK_OK(hcsCreateContext(dev, &ctx_desc, &ctx), "hcsCreateContext");

    /* Buffers */
    const uint32_t n = 64u;
    const uint64_t bytes = (uint64_t)n * sizeof(float);
    hcsBufferDesc bad_buf;
    memset(&bad_buf, 0, sizeof(bad_buf));
    bad_buf.struct_size = 4u;
    bad_buf.size = bytes;
    hcsBuffer a = NULL, b = NULL, c = NULL;
    C_CHECK(hcsBufferCreate(ctx, &bad_buf, &a) == HCS_E_INVALID_ARGUMENT,
            "buffer bad struct_size");

    hcsBufferDesc buf_desc;
    memset(&buf_desc, 0, sizeof(buf_desc));
    buf_desc.struct_size = sizeof(buf_desc);
    buf_desc.usage = HCS_BUFFER_USAGE_STORAGE | HCS_BUFFER_USAGE_HOST_VISIBLE;
    buf_desc.size = bytes;
    C_CHECK_OK(hcsBufferCreate(ctx, &buf_desc, &a), "create a");
    C_CHECK_OK(hcsBufferCreate(ctx, &buf_desc, &b), "create b");
    C_CHECK_OK(hcsBufferCreate(ctx, &buf_desc, &c), "create c");
    C_CHECK(hcsBufferSize(a) == bytes, "buffer size");

    float host_a[64], host_b[64], host_c[64];
    for (uint32_t i = 0; i < n; ++i) {
        host_a[i] = (float)i * 1.0f;
        host_b[i] = 2.0f;
        host_c[i] = -1.0f;
    }
    C_CHECK_OK(hcsBufferUpload(a, 0, host_a, bytes), "upload a");
    C_CHECK_OK(hcsBufferUpload(b, 0, host_b, bytes), "upload b");
    C_CHECK_OK(hcsBufferClear(c, 0, bytes), "clear c");

    /* Kernels, flows, events, dispatch */
    uint32_t kcount = 0;
    C_CHECK_OK(hcsEnumerateKernels(NULL, &kcount), "enumerate kernels count");
    C_CHECK(kcount >= 25u, "expected >= 25 kernels");

    hcsKernel kernel = NULL;
    C_CHECK_OK(hcsKernelCreate(ctx, "vecadd_f32", &kernel), "create vecadd_f32");

    hcsFlowDesc bad_flow;
    memset(&bad_flow, 0, sizeof(bad_flow));
    bad_flow.struct_size = 4u;
    hcsFlow flow = NULL;
    C_CHECK(hcsFlowCreate(ctx, &bad_flow, &flow) == HCS_E_INVALID_ARGUMENT,
            "flow bad struct_size");

    hcsFlowDesc flow_desc;
    memset(&flow_desc, 0, sizeof(flow_desc));
    flow_desc.struct_size = sizeof(flow_desc);
    C_CHECK_OK(hcsFlowCreate(ctx, &flow_desc, &flow), "create flow");

    hcsEvent ev = NULL;
    C_CHECK_OK(hcsEventCreate(ctx, &ev), "create event");

    PushVecAdd push;
    push.n = n;
    push.alpha = 3.0f;
    push.pad0 = 0u;
    push.pad1 = 0u;

    hcsDispatchDesc ddesc;
    memset(&ddesc, 0, sizeof(ddesc));
    ddesc.struct_size = 4u;
    C_CHECK(hcsDispatch(kernel, &ddesc, flow) == HCS_E_INVALID_ARGUMENT,
            "dispatch bad struct_size");

    ddesc.struct_size = sizeof(ddesc);
    ddesc.buffer_count = 3u;
    ddesc.group_count_x = 1u;
    ddesc.group_count_y = 1u;
    ddesc.group_count_z = 1u;
    ddesc.push_constants_size = sizeof(push);
    ddesc.buffers[0] = a;
    ddesc.buffers[1] = b;
    ddesc.buffers[2] = c;
    memcpy(ddesc.push_constants, &push, sizeof(push));

    C_CHECK_OK(hcsDispatch(kernel, &ddesc, flow), "dispatch vecadd");
    C_CHECK_OK(hcsEventRecord(ev, flow), "record event");
    C_CHECK_OK(hcsEventWait(ev, 5000000000ull), "wait event");
    C_CHECK_OK(hcsFlowSynchronize(flow, 5000000000ull), "sync flow");

    C_CHECK_OK(hcsBufferDownload(c, 0, host_c, bytes), "download c");
    for (uint32_t i = 0; i < n; ++i) {
        float want = host_a[i] + 3.0f * host_b[i];
        C_CHECK(fabsf(host_c[i] - want) < 1e-5f, "vecadd output mismatch");
    }

    /* Graph API */
    hcsGraph graph = NULL;
    C_CHECK_OK(hcsGraphCreate(ctx, &graph), "graph create");
    hcsGraphNodeDesc gnode;
    memset(&gnode, 0, sizeof(gnode));
    gnode.struct_size = 4u;
    C_CHECK(hcsGraphAddNode(graph, &gnode) == HCS_E_INVALID_ARGUMENT,
            "graph node bad struct_size");
    gnode.struct_size = sizeof(gnode);
    gnode.kernel = kernel;
    gnode.dispatch = &ddesc;
    gnode.dependency_count = 0u;
    C_CHECK_OK(hcsBufferClear(c, 0, bytes), "clear c before graph");
    C_CHECK_OK(hcsGraphAddNode(graph, &gnode), "graph add node");
    C_CHECK_OK(hcsGraphCompile(graph), "graph compile");
    C_CHECK_OK(hcsGraphRun(graph, flow), "graph run");
    C_CHECK_OK(hcsFlowSynchronize(flow, 5000000000ull), "sync graph flow");
    C_CHECK_OK(hcsBufferDownload(c, 0, host_c, bytes), "download after graph");
    C_CHECK(fabsf(host_c[5] - (host_a[5] + 3.0f * host_b[5])) < 1e-5f,
            "graph vecadd mismatch");

    /* Program API negative checks + null destroys */
    uint32_t bad_spv[6] = {0u, 0u, 0u, 1u, 0u, 0x00010000u};
    hcsProgram prog = NULL;
    C_CHECK(hcsProgramCreateSpirv(ctx, bad_spv, sizeof(bad_spv), &prog) ==
                HCS_E_SPIRV_INVALID,
            "invalid SPIR-V rejected");
    hcsKernel pk = NULL;
    C_CHECK(hcsKernelFromProgram(NULL, &pk) == HCS_E_INVALID_ARGUMENT,
            "null program rejected");

    hcsGraphDestroy(graph);
    /* V20-007 additive GPU timing: supported on Vulkan, honest unsupported on CPU. */
    {
        const hcsResult timing = hcsGpuTimingEnable(ctx, 1);
        C_CHECK(timing == HCS_SUCCESS || timing == HCS_E_UNSUPPORTED_FEATURE,
                "gpu timing enable must be success or honest unsupported");
        if (timing == HCS_SUCCESS) {
            hcsGpuTimeInfo gpu = {0};
            gpu.struct_size = sizeof(gpu);
            C_CHECK_OK(hcsGetLastDispatchGpuTime(ctx, &gpu), "last gpu time");
            C_CHECK_OK(hcsGpuTimingEnable(ctx, 0), "gpu timing disable");
        }
        /* Size-guard contract: an undersized struct is rejected. */
        hcsGpuTimeInfo small = {0};
        small.struct_size = sizeof(uint32_t);
        C_CHECK(hcsGetLastDispatchGpuTime(ctx, &small) == HCS_E_INVALID_ARGUMENT,
                "undersized gpu time struct must be rejected");
    }
    hcsGraphDestroy(NULL);
    hcsProgramDestroy(NULL);
    hcsEventDestroy(ev);
    hcsEventDestroy(NULL);
    hcsFlowDestroy(flow);
    hcsFlowDestroy(NULL);
    hcsKernelDestroy(kernel);
    hcsKernelDestroy(NULL);
    hcsBufferDestroy(c);
    hcsBufferDestroy(b);
    hcsBufferDestroy(a);
    hcsBufferDestroy(NULL);
    hcsDestroyContext(ctx);
    hcsDestroyContext(NULL);

    /* Shutdown and clean re-init */
    C_CHECK_OK(hcsShutdown(), "shutdown 1");
    C_CHECK_OK(hcsInit(&init_desc), "re-init");
    C_CHECK_OK(hcsShutdown(), "shutdown 2");

    printf("C_ABI_SMOKE_PASS api_version=%u version=%s symbols=41\n",
           hcsGetApiVersion(), hcsGetVersionString());
    return 0;
}
