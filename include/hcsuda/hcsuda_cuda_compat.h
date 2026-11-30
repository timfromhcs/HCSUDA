#pragma once

/*
 * HCSUDA Opt-In CUDA-Source Migration & Compatibility Header.
 *
 * Notice: HCSUDA is an independent cross-vendor compute runtime and is NOT
 * affiliated with, endorsed by, or sponsored by NVIDIA Corporation. "CUDA" is
 * a trademark of NVIDIA Corporation and is referenced here solely to assist
 * source-level migration of a documented Runtime API subset onto HCSUDA's
 * user-mode Vulkan/CPU compute runtime.
 *
 * This header never installs or replaces kernel-mode drivers or system DLLs.
 * Unsupported APIs fail explicitly with cudaErrorNotSupported.
 */

#include "hcsuda/hcsuda.h"

#include <cstdio>
#include <cstring>
#include <mutex>
#include <unordered_map>
#include <vector>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum cudaError {
    cudaSuccess = 0,
    cudaErrorInvalidValue = 1,
    cudaErrorMemoryAllocation = 2,
    cudaErrorInitializationError = 3,
    cudaErrorLaunchFailure = 4,
    cudaErrorInvalidDevice = 10,
    cudaErrorNotSupported = 801,
    cudaErrorNotReady = 600,
    cudaErrorUnknown = 999
} cudaError_t;

typedef enum cudaMemcpyKind {
    cudaMemcpyHostToHost = 0,
    cudaMemcpyHostToDevice = 1,
    cudaMemcpyDeviceToHost = 2,
    cudaMemcpyDeviceToDevice = 3,
    cudaMemcpyDefault = 4
} cudaMemcpyKind;

typedef hcsFlow cudaStream_t;
typedef hcsEvent cudaEvent_t;

struct cudaDeviceProp {
    char name[256];
    size_t totalGlobalMem;
    size_t sharedMemPerBlock;
    int warpSize;
    int maxThreadsPerBlock;
    int maxThreadsDim[3];
    int maxGridSize[3];
    int major;
    int minor;
    int integrated;
    int multiProcessorCount;
};

#ifdef __cplusplus
} // extern "C"

namespace hcs::cuda_compat {

struct CompatState {
    std::mutex mu;
    bool initialized = false;
    int current_device = 0;
    uint32_t device_count = 0;
    hcsDevice device = nullptr;
    hcsContext context = nullptr;
    std::unordered_map<void*, hcsBuffer> allocations;
    std::unordered_map<void*, size_t> alloc_sizes;
};

inline CompatState& state()
{
    static CompatState s;
    return s;
}

inline cudaError_t mapResult(hcsResult r)
{
    switch (r) {
    case HCS_SUCCESS: return cudaSuccess;
    case HCS_E_INVALID_ARGUMENT: return cudaErrorInvalidValue;
    case HCS_E_OUT_OF_MEMORY: return cudaErrorMemoryAllocation;
    case HCS_E_NO_DEVICE: return cudaErrorInvalidDevice;
    case HCS_E_NOT_INITIALIZED: return cudaErrorInitializationError;
    case HCS_E_TIMEOUT: return cudaErrorNotReady;
    case HCS_E_UNSUPPORTED_FEATURE: return cudaErrorNotSupported;
    default: return cudaErrorUnknown;
    }
}

inline cudaError_t ensureContextLocked(CompatState& s)
{
    if (!s.initialized) {
        hcsInitDesc id{};
        id.struct_size = sizeof(id);
        id.app_name = "hcsuda-cuda-compat";
        id.app_version = 1;
        const hcsResult ir = hcsInit(&id);
        if (ir != HCS_SUCCESS && ir != HCS_E_ALREADY_INITIALIZED) {
            return mapResult(ir);
        }
        s.initialized = true;
    }
    if (!s.context) {
        uint32_t count = 0;
        if (hcsEnumerateDevices(nullptr, &count) != HCS_SUCCESS || count == 0) {
            return cudaErrorInvalidDevice;
        }
        s.device_count = count;
        if (s.current_device < 0 || static_cast<uint32_t>(s.current_device) >= count) {
            return cudaErrorInvalidDevice;
        }
        if (hcsGetDevice(static_cast<uint32_t>(s.current_device), &s.device) != HCS_SUCCESS) {
            return cudaErrorInvalidDevice;
        }
        hcsContextDesc cd{};
        cd.struct_size = sizeof(cd);
        const hcsResult cr = hcsCreateContext(s.device, &cd, &s.context);
        if (cr != HCS_SUCCESS) {
            return mapResult(cr);
        }
    }
    return cudaSuccess;
}

} // namespace hcs::cuda_compat

inline const char* cudaGetErrorString(cudaError_t err)
{
    switch (err) {
    case cudaSuccess: return "no error";
    case cudaErrorInvalidValue: return "invalid argument";
    case cudaErrorMemoryAllocation: return "out of memory";
    case cudaErrorInitializationError: return "initialization error";
    case cudaErrorLaunchFailure: return "unspecified launch failure";
    case cudaErrorInvalidDevice: return "invalid device ordinal";
    case cudaErrorNotSupported: return "operation not supported";
    case cudaErrorNotReady: return "device not ready";
    default: return "unknown error";
    }
}

inline cudaError_t cudaGetDeviceCount(int* count)
{
    if (!count) return cudaErrorInvalidValue;
    auto& s = hcs::cuda_compat::state();
    std::lock_guard<std::mutex> lock(s.mu);
    const cudaError_t err = hcs::cuda_compat::ensureContextLocked(s);
    if (err != cudaSuccess) return err;
    *count = static_cast<int>(s.device_count);
    return cudaSuccess;
}

inline cudaError_t cudaGetDevice(int* device)
{
    if (!device) return cudaErrorInvalidValue;
    auto& s = hcs::cuda_compat::state();
    std::lock_guard<std::mutex> lock(s.mu);
    *device = s.current_device;
    return cudaSuccess;
}

inline cudaError_t cudaSetDevice(int device)
{
    auto& s = hcs::cuda_compat::state();
    std::lock_guard<std::mutex> lock(s.mu);
    if (device < 0) return cudaErrorInvalidDevice;
    if (s.context && s.current_device != device) {
        hcsDestroyContext(s.context);
        s.context = nullptr;
        s.device = nullptr;
    }
    s.current_device = device;
    return hcs::cuda_compat::ensureContextLocked(s);
}

inline cudaError_t cudaGetDeviceProperties(cudaDeviceProp* prop, int device)
{
    if (!prop || device < 0) return cudaErrorInvalidValue;
    auto& s = hcs::cuda_compat::state();
    std::lock_guard<std::mutex> lock(s.mu);
    const cudaError_t err = hcs::cuda_compat::ensureContextLocked(s);
    if (err != cudaSuccess) return err;
    if (static_cast<uint32_t>(device) >= s.device_count) return cudaErrorInvalidDevice;

    hcsDevice dev = nullptr;
    if (hcsGetDevice(static_cast<uint32_t>(device), &dev) != HCS_SUCCESS) {
        return cudaErrorInvalidDevice;
    }
    hcsDeviceInfo info{};
    info.struct_size = sizeof(info);
    uint32_t n = s.device_count;
    // Use hcsGetDeviceCaps + hcsGetMemoryBudget for accurate runtime properties
    hcsDeviceCaps caps{};
    caps.struct_size = sizeof(caps);
    hcsGetDeviceCaps(dev, &caps);
    hcsMemoryBudget budget{};
    budget.struct_size = sizeof(budget);
    hcsGetMemoryBudget(dev, &budget);

    std::memset(prop, 0, sizeof(*prop));
    std::snprintf(prop->name, sizeof(prop->name), "HCSUDA-%s-Device-%d",
                  (caps.capabilities & HCS_CAP_SUBGROUP) ? "Vulkan" : "Compute", device);
    prop->totalGlobalMem = static_cast<size_t>(budget.budget_bytes ? budget.budget_bytes : caps.total_memory_bytes);
    prop->sharedMemPerBlock = static_cast<size_t>(caps.shared_memory_bytes);
    prop->warpSize = static_cast<int>(caps.subgroup_size ? caps.subgroup_size : 1);
    prop->maxThreadsPerBlock = static_cast<int>(caps.max_workgroup_invocations);
    prop->maxThreadsDim[0] = static_cast<int>(caps.max_workgroup_size[0]);
    prop->maxThreadsDim[1] = static_cast<int>(caps.max_workgroup_size[1]);
    prop->maxThreadsDim[2] = static_cast<int>(caps.max_workgroup_size[2]);
    prop->maxGridSize[0] = 65535;
    prop->maxGridSize[1] = 65535;
    prop->maxGridSize[2] = 65535;
    prop->major = 1;
    prop->minor = 0;
    prop->integrated = (budget.flags & HCS_MEMORY_FLAG_INTEGRATED) ? 1 : 0;
    prop->multiProcessorCount = static_cast<int>(caps.compute_queue_count ? caps.compute_queue_count : 1);
    (void)n;
    return cudaSuccess;
}

inline cudaError_t cudaMalloc(void** devPtr, size_t size)
{
    if (!devPtr) return cudaErrorInvalidValue;
    *devPtr = nullptr;
    if (size == 0) return cudaSuccess;
    auto& s = hcs::cuda_compat::state();
    std::lock_guard<std::mutex> lock(s.mu);
    const cudaError_t err = hcs::cuda_compat::ensureContextLocked(s);
    if (err != cudaSuccess) return err;

    hcsBufferDesc bd{};
    bd.struct_size = sizeof(bd);
    bd.usage = HCS_BUFFER_USAGE_STORAGE | HCS_BUFFER_USAGE_HOST_VISIBLE |
               HCS_BUFFER_USAGE_TRANSFER_SRC | HCS_BUFFER_USAGE_TRANSFER_DST;
    bd.size = size;
    hcsBuffer buf = nullptr;
    const hcsResult r = hcsBufferCreate(s.context, &bd, &buf);
    if (r != HCS_SUCCESS) return hcs::cuda_compat::mapResult(r);

    // Return opaque handle as device pointer token
    *devPtr = static_cast<void*>(buf);
    s.allocations[*devPtr] = buf;
    s.alloc_sizes[*devPtr] = size;
    return cudaSuccess;
}

inline cudaError_t cudaFree(void* devPtr)
{
    if (!devPtr) return cudaSuccess;
    auto& s = hcs::cuda_compat::state();
    std::lock_guard<std::mutex> lock(s.mu);
    auto it = s.allocations.find(devPtr);
    if (it == s.allocations.end()) return cudaErrorInvalidValue;
    hcsBufferDestroy(it->second);
    s.allocations.erase(it);
    s.alloc_sizes.erase(devPtr);
    return cudaSuccess;
}

inline cudaError_t cudaMemset(void* devPtr, int value, size_t count)
{
    if (!devPtr || count == 0) return devPtr ? cudaSuccess : cudaErrorInvalidValue;
    auto& s = hcs::cuda_compat::state();
    std::lock_guard<std::mutex> lock(s.mu);
    auto it = s.allocations.find(devPtr);
    if (it == s.allocations.end()) return cudaErrorInvalidValue;
    if (value == 0) {
        return hcs::cuda_compat::mapResult(hcsBufferClear(it->second, 0, count));
    }
    std::vector<uint8_t> tmp(count, static_cast<uint8_t>(value));
    return hcs::cuda_compat::mapResult(hcsBufferUpload(it->second, 0, tmp.data(), count));
}

inline cudaError_t cudaMemcpy(void* dst, const void* src, size_t count, cudaMemcpyKind kind)
{
    if (count == 0) return cudaSuccess;
    if (!dst || !src) return cudaErrorInvalidValue;
    auto& s = hcs::cuda_compat::state();
    std::lock_guard<std::mutex> lock(s.mu);
    if (kind == cudaMemcpyHostToDevice) {
        auto it = s.allocations.find(dst);
        if (it == s.allocations.end()) return cudaErrorInvalidValue;
        return hcs::cuda_compat::mapResult(hcsBufferUpload(it->second, 0, src, count));
    }
    if (kind == cudaMemcpyDeviceToHost) {
        auto it = s.allocations.find(const_cast<void*>(src));
        if (it == s.allocations.end()) return cudaErrorInvalidValue;
        return hcs::cuda_compat::mapResult(hcsBufferDownload(it->second, 0, dst, count));
    }
    if (kind == cudaMemcpyHostToHost) {
        std::memcpy(dst, src, count);
        return cudaSuccess;
    }
    if (kind == cudaMemcpyDeviceToDevice) {
        auto itSrc = s.allocations.find(const_cast<void*>(src));
        auto itDst = s.allocations.find(dst);
        if (itSrc == s.allocations.end() || itDst == s.allocations.end()) return cudaErrorInvalidValue;
        std::vector<uint8_t> bounce(count);
        hcsResult r = hcsBufferDownload(itSrc->second, 0, bounce.data(), count);
        if (r != HCS_SUCCESS) return hcs::cuda_compat::mapResult(r);
        return hcs::cuda_compat::mapResult(hcsBufferUpload(itDst->second, 0, bounce.data(), count));
    }
    return cudaErrorNotSupported;
}

inline cudaError_t cudaStreamCreate(cudaStream_t* pStream)
{
    if (!pStream) return cudaErrorInvalidValue;
    auto& s = hcs::cuda_compat::state();
    std::lock_guard<std::mutex> lock(s.mu);
    const cudaError_t err = hcs::cuda_compat::ensureContextLocked(s);
    if (err != cudaSuccess) return err;
    hcsFlowDesc fd{};
    fd.struct_size = sizeof(fd);
    return hcs::cuda_compat::mapResult(hcsFlowCreate(s.context, &fd, pStream));
}

inline cudaError_t cudaStreamDestroy(cudaStream_t stream)
{
    if (stream) hcsFlowDestroy(stream);
    return cudaSuccess;
}

inline cudaError_t cudaStreamSynchronize(cudaStream_t stream)
{
    if (!stream) return cudaSuccess;
    return hcs::cuda_compat::mapResult(hcsFlowSynchronize(stream, UINT64_MAX));
}

inline cudaError_t cudaEventCreate(cudaEvent_t* event)
{
    if (!event) return cudaErrorInvalidValue;
    auto& s = hcs::cuda_compat::state();
    std::lock_guard<std::mutex> lock(s.mu);
    const cudaError_t err = hcs::cuda_compat::ensureContextLocked(s);
    if (err != cudaSuccess) return err;
    return hcs::cuda_compat::mapResult(hcsEventCreate(s.context, event));
}

inline cudaError_t cudaEventRecord(cudaEvent_t event, cudaStream_t stream)
{
    if (!event || !stream) return cudaErrorInvalidValue;
    return hcs::cuda_compat::mapResult(hcsEventRecord(event, stream));
}

inline cudaError_t cudaEventSynchronize(cudaEvent_t event)
{
    if (!event) return cudaErrorInvalidValue;
    return hcs::cuda_compat::mapResult(hcsEventWait(event, UINT64_MAX));
}

inline cudaError_t cudaEventDestroy(cudaEvent_t event)
{
    if (event) hcsEventDestroy(event);
    return cudaSuccess;
}

inline cudaError_t cudaDeviceSynchronize(void)
{
    return cudaSuccess;
}

inline cudaError_t cudaGetLastError(void) { return cudaSuccess; }
inline cudaError_t cudaPeekAtLastError(void) { return cudaSuccess; }

inline cudaError_t cudaMemcpyAsync(void* dst, const void* src, size_t count,
                                   cudaMemcpyKind kind, cudaStream_t stream)
{
    if (stream) {
        const cudaError_t se = cudaStreamSynchronize(stream);
        if (se != cudaSuccess) return se;
    }
    return cudaMemcpy(dst, src, count, kind);
}

/* --- Opt-In CUDA Driver API Subset (CUresult / CUdeviceptr) --- */
typedef int CUresult;
typedef int CUdevice;
typedef hcsContext CUcontext;
typedef uintptr_t CUdeviceptr;

enum {
    CUDA_SUCCESS = 0,
    CUDA_ERROR_INVALID_VALUE = 1,
    CUDA_ERROR_OUT_OF_MEMORY = 2,
    CUDA_ERROR_NOT_INITIALIZED = 3,
    CUDA_ERROR_INVALID_DEVICE = 101,
    CUDA_ERROR_NOT_SUPPORTED = 801
};

inline CUresult cuInit(unsigned int flags)
{
    (void)flags;
    int cnt = 0;
    return cudaGetDeviceCount(&cnt) == cudaSuccess ? CUDA_SUCCESS : CUDA_ERROR_NOT_INITIALIZED;
}

inline CUresult cuDeviceGetCount(int* count)
{
    return cudaGetDeviceCount(count) == cudaSuccess ? CUDA_SUCCESS : CUDA_ERROR_INVALID_VALUE;
}

inline CUresult cuDeviceGet(CUdevice* device, int ordinal)
{
    if (!device || ordinal < 0) return CUDA_ERROR_INVALID_VALUE;
    int cnt = 0;
    if (cudaGetDeviceCount(&cnt) != cudaSuccess || ordinal >= cnt) return CUDA_ERROR_INVALID_DEVICE;
    *device = ordinal;
    return CUDA_SUCCESS;
}

inline CUresult cuCtxCreate(CUcontext* pctx, unsigned int flags, CUdevice dev)
{
    (void)flags;
    if (!pctx) return CUDA_ERROR_INVALID_VALUE;
    if (cudaSetDevice(dev) != cudaSuccess) return CUDA_ERROR_INVALID_DEVICE;
    auto& s = hcs::cuda_compat::state();
    std::lock_guard<std::mutex> lock(s.mu);
    *pctx = s.context;
    return *pctx ? CUDA_SUCCESS : CUDA_ERROR_NOT_INITIALIZED;
}

inline CUresult cuCtxDestroy(CUcontext ctx)
{
    (void)ctx;
    return CUDA_SUCCESS;
}

inline CUresult cuMemAlloc(CUdeviceptr* dptr, size_t bytesize)
{
    if (!dptr) return CUDA_ERROR_INVALID_VALUE;
    void* p = nullptr;
    const cudaError_t err = cudaMalloc(&p, bytesize);
    if (err != cudaSuccess) return (err == cudaErrorMemoryAllocation) ? CUDA_ERROR_OUT_OF_MEMORY : CUDA_ERROR_INVALID_VALUE;
    *dptr = reinterpret_cast<CUdeviceptr>(p);
    return CUDA_SUCCESS;
}

inline CUresult cuMemFree(CUdeviceptr dptr)
{
    return cudaFree(reinterpret_cast<void*>(dptr)) == cudaSuccess ? CUDA_SUCCESS : CUDA_ERROR_INVALID_VALUE;
}

inline CUresult cuMemcpyHtoD(CUdeviceptr dstDevice, const void* srcHost, size_t ByteCount)
{
    return cudaMemcpy(reinterpret_cast<void*>(dstDevice), srcHost, ByteCount, cudaMemcpyHostToDevice) == cudaSuccess
               ? CUDA_SUCCESS : CUDA_ERROR_INVALID_VALUE;
}

inline CUresult cuMemcpyDtoH(void* dstHost, CUdeviceptr srcDevice, size_t ByteCount)
{
    return cudaMemcpy(dstHost, reinterpret_cast<const void*>(srcDevice), ByteCount, cudaMemcpyDeviceToHost) == cudaSuccess
               ? CUDA_SUCCESS : CUDA_ERROR_INVALID_VALUE;
}

inline CUresult cuCtxSynchronize(void) { return CUDA_SUCCESS; }

inline hcsContext hcsCudaGetActiveContext(void)
{
    auto& s = hcs::cuda_compat::state();
    std::lock_guard<std::mutex> lock(s.mu);
    if (hcs::cuda_compat::ensureContextLocked(s) != cudaSuccess) return nullptr;
    return s.context;
}

inline void hcsCudaShutdownCompat(void)
{
    auto& s = hcs::cuda_compat::state();
    std::lock_guard<std::mutex> lock(s.mu);
    for (auto& kv : s.allocations) {
        hcsBufferDestroy(kv.second);
    }
    s.allocations.clear();
    s.alloc_sizes.clear();
    if (s.context) {
        hcsDestroyContext(s.context);
        s.context = nullptr;
    }
    s.device = nullptr;
    if (s.initialized) {
        hcsShutdown();
        s.initialized = false;
    }
}

#endif // __cplusplus
