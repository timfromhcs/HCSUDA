#pragma once

/*
 * HCSUDA stable C ABI (HCS_API_VERSION 1).
 *
 * All handles are opaque. Structs carry struct_size and are versioned.
 * No Vulkan handle is ever exposed through this header.
 */

#include <stddef.h>

#include "hcsuda_errors.h"
#include "hcsuda_types.h"
#include "hcsuda_version.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef HCS_API
#define HCS_API
#endif

typedef struct hcs_device_t hcs_device_t;
typedef struct hcs_context_t hcs_context_t;
typedef struct hcs_buffer_t hcs_buffer_t;
typedef struct hcs_flow_t hcs_flow_t;
typedef struct hcs_kernel_t hcs_kernel_t;
typedef struct hcs_event_t hcs_event_t;
typedef struct hcs_program_t hcs_program_t;
typedef struct hcs_graph_t hcs_graph_t;

typedef hcs_device_t* hcsDevice;
typedef hcs_context_t* hcsContext;
typedef hcs_buffer_t* hcsBuffer;
typedef hcs_flow_t* hcsFlow;
typedef hcs_kernel_t* hcsKernel;
typedef hcs_event_t* hcsEvent;
typedef hcs_program_t* hcsProgram;
typedef hcs_graph_t* hcsGraph;

/* Lifetime ---------------------------------------------------------------- */

HCS_API hcsResult hcsInit(const hcsInitDesc* desc);
HCS_API hcsResult hcsShutdown(void);
HCS_API const char* hcsGetVersionString(void);
HCS_API uint32_t hcsGetApiVersion(void);

/* Devices ----------------------------------------------------------------- */

/*
 * Enumerates devices. On entry *count holds the capacity of `out`; on success
 * it holds the number written. Passing NULL for `out` queries the count.
 */
HCS_API hcsResult hcsEnumerateDevices(hcsDeviceInfo* out, uint32_t* count);
HCS_API hcsResult hcsGetDevice(uint32_t index, hcsDevice* out_device);
HCS_API hcsResult hcsGetDeviceCaps(hcsDevice device, hcsDeviceCaps* caps);
HCS_API hcsResult hcsGetMemoryBudget(hcsDevice device, hcsMemoryBudget* out);

/* Contexts ---------------------------------------------------------------- */

HCS_API hcsResult hcsCreateContext(hcsDevice device, const hcsContextDesc* desc,
                                   hcsContext* out_context);
HCS_API void hcsDestroyContext(hcsContext context);

/* Buffers ----------------------------------------------------------------- */

HCS_API hcsResult hcsBufferCreate(hcsContext context, const hcsBufferDesc* desc,
                                  hcsBuffer* out_buffer);
HCS_API hcsResult hcsBufferUpload(hcsBuffer buffer, uint64_t offset, const void* src,
                                  uint64_t size);
HCS_API hcsResult hcsBufferDownload(hcsBuffer buffer, uint64_t offset, void* dst,
                                    uint64_t size);
HCS_API hcsResult hcsBufferClear(hcsBuffer buffer, uint64_t offset, uint64_t size);
HCS_API void hcsBufferDestroy(hcsBuffer buffer);
HCS_API uint64_t hcsBufferSize(hcsBuffer buffer);

/* Flows ------------------------------------------------------------------- */

HCS_API hcsResult hcsFlowCreate(hcsContext context, const hcsFlowDesc* desc,
                                hcsFlow* out_flow);
HCS_API hcsResult hcsFlowSynchronize(hcsFlow flow, uint64_t timeout_ns);
HCS_API void hcsFlowDestroy(hcsFlow flow);

/*
 * EXPERIMENTAL additive (V20-007): per-dispatch GPU timestamps on the Vulkan backend.
 * Enable per context, then read the time of the most recently completed dispatch.
 * The CPU backend returns HCS_E_UNSUPPORTED_FEATURE (honest wall-clock fallback).
 * Values include the dispatch's command-buffer span on the GPU timeline, not host
 * submit or wait overhead. Capability-gated on timestampValidBits > 0.
 */
typedef struct hcsGpuTimeInfo {
    uint32_t struct_size; /* set to sizeof(hcsGpuTimeInfo) before calling */
    uint32_t valid;       /* 1 when gpu_ns holds a fresh measurement */
    uint64_t gpu_ns;      /* measured GPU time in nanoseconds */
} hcsGpuTimeInfo;

HCS_API hcsResult hcsGpuTimingEnable(hcsContext context, uint32_t enabled);
HCS_API hcsResult hcsGetLastDispatchGpuTime(hcsContext context, hcsGpuTimeInfo* out);

/* Kernels and dispatch ---------------------------------------------------- */

/* Additive, ABI-compatible kernel inventory (HCS_API_VERSION stays 1). */
typedef struct hcsKernelInfo {
    uint32_t struct_size;   /* set to sizeof(hcsKernelInfo) before calling */
    char name[64];          /* NUL-terminated built-in kernel name */
    uint32_t local_size_x;  /* dispatch workgroup X dimension */
} hcsKernelInfo;

HCS_API hcsResult hcsEnumerateKernels(hcsKernelInfo* out, uint32_t* count);

/*
 * Creates a handle to a built-in, verified kernel. The supported set is
 * published in docs/api/kernels.md and enumerable with hcsEnumerateKernels;
 * unknown names return HCS_E_KERNEL_NOT_FOUND.
 */
HCS_API hcsResult hcsKernelCreate(hcsContext context, const char* name,
                                  hcsKernel* out_kernel);
HCS_API void hcsKernelDestroy(hcsKernel kernel);
HCS_API hcsResult hcsDispatch(hcsKernel kernel, const hcsDispatchDesc* desc,
                              hcsFlow flow);

/*
 * EXPERIMENTAL HCS_API_VERSION 1 extension: load SPIR-V produced by HCSCC from a
 * verified HCSIR module. Only the Vulkan backend accepts it; the CPU backend
 * returns HCS_E_UNSUPPORTED_FEATURE. No entry-point reflection is performed: the
 * shader must expose `main`. This is not a general SPIR-V loader guarantee.
 */
HCS_API hcsResult hcsProgramCreateSpirv(hcsContext context, const void* spirv,
                                        size_t byte_size, hcsProgram* out_program);
HCS_API void hcsProgramDestroy(hcsProgram program);
HCS_API hcsResult hcsKernelFromProgram(hcsProgram program, hcsKernel* out_kernel);

/*
 * EXPERIMENTAL HCSGraph subset: nodes are added in topological order; every dependency
 * must refer to an earlier node index. Replay dispatches nodes sequentially on one flow.
 * No parallel DAG scheduling is claimed.
 */
typedef struct hcsGraphNodeDesc {
    uint32_t struct_size;
    hcsKernel kernel;
    const hcsDispatchDesc* dispatch;
    uint32_t dependency_count;
    uint32_t dependencies[8];
} hcsGraphNodeDesc;

HCS_API hcsResult hcsGraphCreate(hcsContext context, hcsGraph* out_graph);
HCS_API hcsResult hcsGraphAddNode(hcsGraph graph, const hcsGraphNodeDesc* node);
HCS_API hcsResult hcsGraphCompile(hcsGraph graph);
HCS_API hcsResult hcsGraphRun(hcsGraph graph, hcsFlow flow);
HCS_API void hcsGraphDestroy(hcsGraph graph);

/* Events: flow-order markers with a fence-equivalent wait ------------------- */
HCS_API hcsResult hcsEventCreate(hcsContext context, hcsEvent* out_event);
HCS_API hcsResult hcsEventRecord(hcsEvent event, hcsFlow flow);
HCS_API hcsResult hcsEventWait(hcsEvent event, uint64_t timeout_ns);
HCS_API void hcsEventDestroy(hcsEvent event);

/* Diagnostics ------------------------------------------------------------- */

HCS_API const char* hcsBackendName(uint32_t backend_kind);
HCS_API const char* hcsDeviceKindName(uint32_t device_kind);

#ifdef __cplusplus
}
#endif
