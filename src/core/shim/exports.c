/*
 * HCSUDA shared-library shim (V19-004).
 *
 * Thin forwarders: every exported function calls the stable C ABI entry point
 * from hcsuda.h with the same arguments and returns the same result. No logic,
 * no validation, no state — the core runtime owns all behavior. The only reason
 * this file exists is that foreign-language bindings (Rust via hcsuda-rt) load
 * one shared library rather than linking C++ static archives directly.
 *
 * Linked statically against hcsuda_core; the Vulkan loader (if enabled) stays
 * external as for every other HCSUDA binary.
 */

#include "hcsuda/hcsuda.h"

#if defined(_WIN32) && defined(HCS_SHIM_EXPORTS)
#define HCS_SHIM_API __declspec(dllexport)
#else
#define HCS_SHIM_API
#endif

HCS_SHIM_API hcsResult hcsShimInit(const hcsInitDesc* desc)
{
    return hcsInit(desc);
}

HCS_SHIM_API hcsResult hcsShimShutdown(void)
{
    return hcsShutdown();
}

HCS_SHIM_API hcsResult hcsShimEnumerateDevices(hcsDeviceInfo* out, uint32_t* count)
{
    return hcsEnumerateDevices(out, count);
}

HCS_SHIM_API hcsResult hcsShimGetDevice(uint32_t index, hcsDevice* out_device)
{
    return hcsGetDevice(index, out_device);
}

HCS_SHIM_API hcsResult hcsShimGetMemoryBudget(hcsDevice device, hcsMemoryBudget* out)
{
    return hcsGetMemoryBudget(device, out);
}

HCS_SHIM_API hcsResult hcsShimCreateContext(hcsDevice device, const hcsContextDesc* desc,
                                            hcsContext* out_context)
{
    return hcsCreateContext(device, desc, out_context);
}

HCS_SHIM_API void hcsShimDestroyContext(hcsContext context)
{
    hcsDestroyContext(context);
}

HCS_SHIM_API hcsResult hcsShimBufferCreate(hcsContext context, const hcsBufferDesc* desc,
                                           hcsBuffer* out_buffer)
{
    return hcsBufferCreate(context, desc, out_buffer);
}

HCS_SHIM_API hcsResult hcsShimBufferUpload(hcsBuffer buffer, uint64_t offset, const void* src,
                                           uint64_t size)
{
    return hcsBufferUpload(buffer, offset, src, size);
}

HCS_SHIM_API hcsResult hcsShimBufferDownload(hcsBuffer buffer, uint64_t offset, void* dst,
                                             uint64_t size)
{
    return hcsBufferDownload(buffer, offset, dst, size);
}

HCS_SHIM_API hcsResult hcsShimBufferClear(hcsBuffer buffer, uint64_t offset, uint64_t size)
{
    return hcsBufferClear(buffer, offset, size);
}

HCS_SHIM_API uint64_t hcsShimBufferSize(hcsBuffer buffer)
{
    return hcsBufferSize(buffer);
}

HCS_SHIM_API void hcsShimBufferDestroy(hcsBuffer buffer)
{
    hcsBufferDestroy(buffer);
}

HCS_SHIM_API hcsResult hcsShimFlowCreate(hcsContext context, const hcsFlowDesc* desc,
                                         hcsFlow* out_flow)
{
    return hcsFlowCreate(context, desc, out_flow);
}

HCS_SHIM_API hcsResult hcsShimFlowSynchronize(hcsFlow flow, uint64_t timeout_ns)
{
    return hcsFlowSynchronize(flow, timeout_ns);
}

HCS_SHIM_API void hcsShimFlowDestroy(hcsFlow flow)
{
    hcsFlowDestroy(flow);
}

HCS_SHIM_API hcsResult hcsShimKernelCreate(hcsContext context, const char* name,
                                           hcsKernel* out_kernel)
{
    return hcsKernelCreate(context, name, out_kernel);
}

HCS_SHIM_API void hcsShimKernelDestroy(hcsKernel kernel)
{
    hcsKernelDestroy(kernel);
}

HCS_SHIM_API hcsResult hcsShimDispatch(hcsKernel kernel, const hcsDispatchDesc* desc,
                                       hcsFlow flow)
{
    return hcsDispatch(kernel, desc, flow);
}

HCS_SHIM_API hcsResult hcsShimGetLastError(hcsErrorInfo* out_info)
{
    return hcsGetLastError(out_info);
}

HCS_SHIM_API const char* hcsShimResultString(hcsResult result)
{
    return hcsResultString(result);
}

HCS_SHIM_API const char* hcsShimGetVersionString(void)
{
    return hcsGetVersionString();
}

HCS_SHIM_API uint32_t hcsShimGetApiVersion(void)
{
    return hcsGetApiVersion();
}

HCS_SHIM_API hcsResult hcsShimProgramCreateSpirv(hcsContext context, const void* spirv,
                                                 size_t byte_size, hcsProgram* out_program)
{
    return hcsProgramCreateSpirv(context, spirv, byte_size, out_program);
}

HCS_SHIM_API hcsResult hcsShimKernelFromProgram(hcsProgram program, hcsKernel* out_kernel)
{
    return hcsKernelFromProgram(program, out_kernel);
}
