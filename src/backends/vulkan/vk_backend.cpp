/*
 * Vulkan compute backend.
 *
 * Design notes (see docs/architecture/ADR-0002-vulkan-backend.md):
 *  - vulkan-1.dll is loaded dynamically. HCSUDA never ships or replaces it.
 *  - Every capability is queried, never assumed.
 *  - Buffers are host-visible + coherent in V1. On integrated GPUs this is the
 *    native path; on discrete GPUs it is a documented, slower fallback.
 *  - Dispatches are synchronous per submission in V1 (submit + fence wait).
 */

#include "core/internal.h"

#if defined(HCS_ENABLE_VULKAN) && HCS_ENABLE_VULKAN

#include "backends/vulkan/generated_shaders.h"
#include "model_store/sha256.h"

#include <vulkan/vulkan.h>
#include <windows.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <functional>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace hcs {
namespace {

#define HCS_VK_GLOBAL_FUNCS(X)                 \
    X(vkEnumerateInstanceVersion)              \
    X(vkEnumerateInstanceExtensionProperties)  \
    X(vkEnumerateInstanceLayerProperties)      \
    X(vkCreateInstance)

#define HCS_VK_INSTANCE_FUNCS(X)                              \
    X(vkDestroyInstance)                                      \
    X(vkEnumeratePhysicalDevices)                             \
    X(vkGetPhysicalDeviceProperties)                          \
    X(vkGetPhysicalDeviceProperties2)                         \
    X(vkGetPhysicalDeviceFeatures)                            \
    X(vkGetPhysicalDeviceFeatures2)                           \
    X(vkGetPhysicalDeviceMemoryProperties)                    \
    X(vkGetPhysicalDeviceMemoryProperties2)                   \
    X(vkGetPhysicalDeviceQueueFamilyProperties)               \
    X(vkEnumerateDeviceExtensionProperties)                   \
    X(vkCreateDevice)

#define HCS_VK_DEVICE_FUNCS(X)                                \
    X(vkDestroyDevice)                                        \
    X(vkGetDeviceQueue)                                       \
    X(vkDeviceWaitIdle)                                       \
    X(vkCreateCommandPool)                                    \
    X(vkDestroyCommandPool)                                   \
    X(vkAllocateCommandBuffers)                               \
    X(vkBeginCommandBuffer)                                   \
    X(vkEndCommandBuffer)                                     \
    X(vkCreateShaderModule)                                   \
    X(vkDestroyShaderModule)                                  \
    X(vkCreateDescriptorSetLayout)                            \
    X(vkDestroyDescriptorSetLayout)                           \
    X(vkCreatePipelineLayout)                                 \
    X(vkDestroyPipelineLayout)                                \
    X(vkCreateComputePipelines)                               \
    X(vkDestroyPipeline)                                      \
    X(vkCreatePipelineCache)                                  \
    X(vkGetPipelineCacheData)                                 \
    X(vkDestroyPipelineCache)                                 \
    X(vkCreateDescriptorPool)                                 \
    X(vkDestroyDescriptorPool)                                \
    X(vkAllocateDescriptorSets)                               \
    X(vkFreeDescriptorSets)                                   \
    X(vkResetDescriptorPool)                                  \
    X(vkUpdateDescriptorSets)                                 \
    X(vkCreateBuffer)                                         \
    X(vkDestroyBuffer)                                        \
    X(vkGetBufferMemoryRequirements)                          \
    X(vkAllocateMemory)                                       \
    X(vkFreeMemory)                                           \
    X(vkBindBufferMemory)                                     \
    X(vkMapMemory)                                            \
    X(vkUnmapMemory)                                          \
    X(vkCreateFence)                                          \
    X(vkDestroyFence)                                         \
    X(vkFreeCommandBuffers)                                   \
    X(vkWaitForFences)                                        \
    X(vkGetFenceStatus)                                       \
    X(vkResetFences)                                          \
    X(vkQueueSubmit)                                          \
    X(vkCreateSemaphore)                                      \
    X(vkDestroySemaphore)                                     \
    X(vkWaitSemaphores)                                       \
    X(vkSignalSemaphore)                                      \
    X(vkCreateQueryPool)                                      \
    X(vkDestroyQueryPool)                                     \
    X(vkCmdResetQueryPool)                                    \
    X(vkCmdWriteTimestamp)                                    \
    X(vkGetQueryPoolResults)                                  \
    X(vkCmdBindPipeline)                                      \
    X(vkCmdBindDescriptorSets)                                \
    X(vkCmdPushConstants)                                     \
    X(vkCmdPipelineBarrier)                                   \
    X(vkCmdCopyBuffer)                                        \
    X(vkCmdDispatch)

struct VkApi {
    HMODULE module = nullptr;
    PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr = nullptr;
    PFN_vkGetDeviceProcAddr vkGetDeviceProcAddr = nullptr;

#define HCS_VK_DECL(name) PFN_##name name = nullptr;
    HCS_VK_GLOBAL_FUNCS(HCS_VK_DECL)
    HCS_VK_INSTANCE_FUNCS(HCS_VK_DECL)
    HCS_VK_DEVICE_FUNCS(HCS_VK_DECL)
#undef HCS_VK_DECL

    bool loadGlobal()
    {
        module = LoadLibraryW(L"vulkan-1.dll");
        if (!module) {
            return false;
        }
        vkGetInstanceProcAddr = reinterpret_cast<PFN_vkGetInstanceProcAddr>(
            GetProcAddress(module, "vkGetInstanceProcAddr"));
        if (!vkGetInstanceProcAddr) {
            return false;
        }
#define HCS_VK_LOAD_GLOBAL(name) \
    name = reinterpret_cast<PFN_##name>(vkGetInstanceProcAddr(nullptr, #name));
        HCS_VK_GLOBAL_FUNCS(HCS_VK_LOAD_GLOBAL)
#undef HCS_VK_LOAD_GLOBAL
        /* vkEnumerateInstanceVersion is optional: absent means Vulkan 1.0. */
        return vkCreateInstance != nullptr;
    }

    bool loadInstance(VkInstance instance)
    {
#define HCS_VK_LOAD_INSTANCE(name)                                         \
    name = reinterpret_cast<PFN_##name>(vkGetInstanceProcAddr(instance, #name)); \
    if (!name) {                                                           \
        return false;                                                      \
    }
        HCS_VK_INSTANCE_FUNCS(HCS_VK_LOAD_INSTANCE)
#undef HCS_VK_LOAD_INSTANCE
        vkGetDeviceProcAddr = reinterpret_cast<PFN_vkGetDeviceProcAddr>(
            vkGetInstanceProcAddr(instance, "vkGetDeviceProcAddr"));
        return vkGetDeviceProcAddr != nullptr;
    }

    bool loadDevice(VkDevice device)
    {
#define HCS_VK_LOAD_DEVICE(name)                                        \
    name = reinterpret_cast<PFN_##name>(vkGetDeviceProcAddr(device, #name)); \
    if (!name) {                                                        \
        return false;                                                   \
    }
        HCS_VK_DEVICE_FUNCS(HCS_VK_LOAD_DEVICE)
#undef HCS_VK_LOAD_DEVICE
        return true;
    }
};

VkApi g_api;
VkInstance g_instance = VK_NULL_HANDLE;
uint32_t g_instanceApiVersion = VK_API_VERSION_1_0;
std::mutex g_initMutex;
bool g_initialized = false;

/* Persistent pipeline cache: own bounded binary format wrapping the data returned by
 * vkGetPipelineCacheData. Corrupt, stale or oversized files are ignored, never trusted. */
constexpr char kCacheMagic[8] = {'H', 'C', 'S', 'P', 'C', '1', '\0', '\0'};
constexpr uint64_t kMaxCacheBytes = 8ull << 20;
struct CacheHeader {
    char magic[8];
    char key[64];
    uint64_t dataBytes;
};
static_assert(sizeof(CacheHeader) == 80, "pipeline cache header layout changed");

std::string pipelineCacheKey(const VkPhysicalDeviceProperties& props)
{
    hcs::models::Sha256 hash;
    hash.update(&props.vendorID, sizeof(props.vendorID));
    hash.update(&props.deviceID, sizeof(props.deviceID));
    hash.update(&props.driverVersion, sizeof(props.driverVersion));
    hash.update(&props.apiVersion, sizeof(props.apiVersion));
    hash.update(props.pipelineCacheUUID, sizeof(props.pipelineCacheUUID));
    const char* version = hcsGetVersionString();
    hash.update(version, std::strlen(version));
    const char* tag = "hcs-pipeline-v1";
    hash.update(tag, std::strlen(tag));
    return hash.finish();
}

std::filesystem::path pipelineCachePath(const std::string& dir, const std::string& key)
{
    return std::filesystem::path(dir) / ("hcs-pipeline-" + key + ".bin");
}

bool loadPipelineCache(const std::string& dir, const std::string& key,
                       std::vector<unsigned char>* out)
{
    std::ifstream file(pipelineCachePath(dir, key), std::ios::binary);
    if (!file) {
        return false;
    }
    file.seekg(0, std::ios::end);
    const std::streamoff size = file.tellg();
    if (size < static_cast<std::streamoff>(sizeof(CacheHeader)) ||
        size > static_cast<std::streamoff>(sizeof(CacheHeader) + kMaxCacheBytes)) {
        return false;
    }
    file.seekg(0, std::ios::beg);
    CacheHeader header{};
    file.read(reinterpret_cast<char*>(&header), sizeof(header));
    if (std::memcmp(header.magic, kCacheMagic, sizeof(kCacheMagic)) != 0 ||
        std::strncmp(header.key, key.c_str(), sizeof(header.key)) != 0 ||
        header.dataBytes != static_cast<uint64_t>(size - sizeof(CacheHeader)) ||
        (header.dataBytes % 4u) != 0u) {
        return false;
    }
    out->resize(static_cast<size_t>(header.dataBytes));
    if (header.dataBytes && !file.read(reinterpret_cast<char*>(out->data()),
                                       static_cast<std::streamsize>(header.dataBytes))) {
        out->clear();
        return false;
    }
    return true;
}

void savePipelineCache(const std::string& dir, const std::string& key,
                       const std::vector<unsigned char>& data)
{
    if (data.empty() || data.size() > kMaxCacheBytes || (data.size() % 4u) != 0u) {
        return;
    }
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    if (ec) {
        return;
    }
    const auto path = pipelineCachePath(dir, key);
    const auto temporary = std::filesystem::path(path.string() + ".tmp");
    std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
    if (!file) {
        return;
    }
    CacheHeader header{};
    std::memcpy(header.magic, kCacheMagic, sizeof(kCacheMagic));
    std::strncpy(header.key, key.c_str(), sizeof(header.key) - 1);
    header.dataBytes = data.size();
    file.write(reinterpret_cast<const char*>(&header), sizeof(header));
    file.write(reinterpret_cast<const char*>(data.data()),
               static_cast<std::streamsize>(data.size()));
    file.close();
    std::filesystem::rename(temporary, path, ec);
}

const char* vkVendorName(uint32_t vendorId)
{
    switch (vendorId) {
    case 0x1002: return "AMD";
    case 0x10DE: return "NVIDIA";
    case 0x8086: return "Intel";
    case 0x106B: return "Apple";
    case 0x13B5: return "Arm";
    case 0x5143: return "Qualcomm";
    default: return "Unknown";
    }
}

const char* vkResultName(VkResult result)
{
    switch (result) {
    case VK_SUCCESS: return "VK_SUCCESS";
    case VK_NOT_READY: return "VK_NOT_READY";
    case VK_TIMEOUT: return "VK_TIMEOUT";
    case VK_ERROR_OUT_OF_HOST_MEMORY: return "VK_ERROR_OUT_OF_HOST_MEMORY";
    case VK_ERROR_OUT_OF_DEVICE_MEMORY: return "VK_ERROR_OUT_OF_DEVICE_MEMORY";
    case VK_ERROR_INITIALIZATION_FAILED: return "VK_ERROR_INITIALIZATION_FAILED";
    case VK_ERROR_DEVICE_LOST: return "VK_ERROR_DEVICE_LOST";
    case VK_ERROR_MEMORY_MAP_FAILED: return "VK_ERROR_MEMORY_MAP_FAILED";
    case VK_ERROR_LAYER_NOT_PRESENT: return "VK_ERROR_LAYER_NOT_PRESENT";
    case VK_ERROR_EXTENSION_NOT_PRESENT: return "VK_ERROR_EXTENSION_NOT_PRESENT";
    case VK_ERROR_FEATURE_NOT_PRESENT: return "VK_ERROR_FEATURE_NOT_PRESENT";
    case VK_ERROR_INCOMPATIBLE_DRIVER: return "VK_ERROR_INCOMPATIBLE_DRIVER";
    default: return "VK_ERROR_UNKNOWN";
    }
}

hcsResult mapVkResult(VkResult result, const char* operation)
{
    if (result == VK_SUCCESS) {
        return HCS_SUCCESS;
    }
    hcsResult mapped = HCS_E_INTERNAL;
    if (result == VK_ERROR_OUT_OF_DEVICE_MEMORY || result == VK_ERROR_OUT_OF_HOST_MEMORY) {
        mapped = HCS_E_OUT_OF_MEMORY;
    } else if (result == VK_ERROR_DEVICE_LOST) {
        mapped = HCS_E_DEVICE_LOST;
    } else if (result == VK_TIMEOUT) {
        mapped = HCS_E_TIMEOUT;
    } else if (result == VK_ERROR_FEATURE_NOT_PRESENT) {
        mapped = HCS_E_UNSUPPORTED_FEATURE;
    }
    return fail(mapped, operation,
                std::string("Vulkan call failed: ") + vkResultName(result),
                static_cast<int>(result));
}

bool initVulkanGlobal()
{
    std::lock_guard<std::mutex> lock(g_initMutex);
    if (g_initialized) {
        return true;
    }
    if (!g_api.module && !g_api.loadGlobal()) {
        return false;
    }
    uint32_t apiVersion = VK_API_VERSION_1_0;
    if (g_api.vkEnumerateInstanceVersion) {
        if (g_api.vkEnumerateInstanceVersion(&apiVersion) != VK_SUCCESS) {
            apiVersion = VK_API_VERSION_1_0;
        }
    }
    /* V20-006: request up to 1.2 (needed for the timelineSemaphore feature chain).
     * Loaders below 1.2 keep the old 1.1/1.0 request; the flow then falls back to
     * fences on its own. Never request a version above what the loader reports. */
    const uint32_t cap = VK_API_VERSION_1_2;
    const uint32_t wanted = apiVersion < cap ? apiVersion : cap;
    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "HCSUDA";
    app.applicationVersion = VK_MAKE_VERSION(HCS_VERSION_MAJOR, HCS_VERSION_MINOR, 0);
    app.pEngineName = "HCS-Core";
    app.engineVersion = VK_MAKE_VERSION(HCS_VERSION_MAJOR, HCS_VERSION_MINOR, 0);
    app.apiVersion = wanted;

    VkInstanceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    info.pApplicationInfo = &app;

    const char* validationLayer = "VK_LAYER_KHRONOS_validation";
#if defined(HCS_USE_VALIDATION_LAYERS) && HCS_USE_VALIDATION_LAYERS
    uint32_t layerCount = 0;
    if (g_api.vkEnumerateInstanceLayerProperties(&layerCount, nullptr) != VK_SUCCESS) {
        std::fprintf(stderr, "[hcs] cannot enumerate Vulkan instance layers\n");
        return false;
    }
    std::vector<VkLayerProperties> layers(layerCount);
    if (layerCount > 0 && g_api.vkEnumerateInstanceLayerProperties(&layerCount, layers.data()) !=
                              VK_SUCCESS) {
        return false;
    }
    bool found = false;
    for (const auto& layer : layers) {
        if (std::strcmp(layer.layerName, validationLayer) == 0) {
            found = true;
        }
    }
    if (!found) {
        std::fprintf(stderr,
                     "[hcs] validation build requested but VK_LAYER_KHRONOS_validation "
                     "is not installed\n");
        return false;
    }
    info.enabledLayerCount = 1;
    info.ppEnabledLayerNames = &validationLayer;
    std::fprintf(stderr, "[hcs] Vulkan validation layer enabled\n");
#else
    (void)validationLayer;
#endif

    VkInstance instance = VK_NULL_HANDLE;
    const VkResult result = g_api.vkCreateInstance(&info, nullptr, &instance);
    if (result != VK_SUCCESS || instance == VK_NULL_HANDLE) {
        std::fprintf(stderr, "[hcs] Vulkan instance creation failed: %s\n",
                     vkResultName(result));
        return false;
    }
    if (!g_api.loadInstance(instance)) {
        std::fprintf(stderr, "[hcs] Vulkan instance functions unavailable\n");
        g_api.vkDestroyInstance(instance, nullptr);
        return false;
    }
    g_instance = instance;
    g_instanceApiVersion = wanted;
    g_initialized = true;
    return true;
}

bool deviceHasExtension(VkPhysicalDevice physical, const char* name)
{
    uint32_t count = 0;
    if (g_api.vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr) !=
        VK_SUCCESS) {
        return false;
    }
    std::vector<VkExtensionProperties> extensions(count);
    if (count > 0 &&
        g_api.vkEnumerateDeviceExtensionProperties(physical, nullptr, &count,
                                                   extensions.data()) != VK_SUCCESS) {
        return false;
    }
    for (const auto& ext : extensions) {
        if (std::strcmp(ext.extensionName, name) == 0) {
            return true;
        }
    }
    return false;
}

bool queryMemoryBudget(VkPhysicalDevice physical, VkPhysicalDeviceMemoryProperties* outProps,
                       VkPhysicalDeviceMemoryBudgetPropertiesEXT* outBudget, bool* hasBudget)
{
    VkPhysicalDeviceMemoryProperties2 props2{};
    props2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2;
    VkPhysicalDeviceMemoryBudgetPropertiesEXT budget{};
    budget.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_BUDGET_PROPERTIES_EXT;

    const bool extension = g_instanceApiVersion >= VK_API_VERSION_1_1 &&
                           deviceHasExtension(physical, VK_EXT_MEMORY_BUDGET_EXTENSION_NAME);
    if (extension) {
        props2.pNext = &budget;
    }
    if (g_instanceApiVersion >= VK_API_VERSION_1_1 && g_api.vkGetPhysicalDeviceMemoryProperties2) {
        g_api.vkGetPhysicalDeviceMemoryProperties2(physical, &props2);
    } else if (g_api.vkGetPhysicalDeviceMemoryProperties) {
        g_api.vkGetPhysicalDeviceMemoryProperties(physical, &props2.memoryProperties);
    } else {
        return false;
    }
    if (outProps) {
        *outProps = props2.memoryProperties;
    }
    if (outBudget) {
        *outBudget = budget;
    }
    if (hasBudget) {
        *hasBudget = extension;
    }
    return true;
}

uint64_t heapTotals(const VkPhysicalDeviceMemoryProperties& props,
                    const VkPhysicalDeviceMemoryBudgetPropertiesEXT* budget, bool hasBudget,
                    uint64_t* outUsage)
{
    uint64_t total = 0;
    uint64_t usage = 0;
    for (uint32_t i = 0; i < props.memoryHeapCount; ++i) {
        if ((props.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) == 0) {
            continue;
        }
        total += props.memoryHeaps[i].size;
        if (hasBudget && budget) {
            usage += budget->heapUsage[i];
        }
    }
    if (outUsage) {
        *outUsage = usage;
    }
    return total;
}

void fillDeviceCapabilities(hcs_device_t* device, VkPhysicalDevice physical,
                            const VkPhysicalDeviceProperties& props)
{
    hcsDeviceCaps& caps = device->caps;
    caps.struct_size = sizeof(caps);
    caps.capabilities = HCS_CAP_BASE_COMPUTE;
    caps.max_workgroup_invocations = props.limits.maxComputeWorkGroupInvocations;
    caps.max_workgroup_size[0] = props.limits.maxComputeWorkGroupSize[0];
    caps.max_workgroup_size[1] = props.limits.maxComputeWorkGroupSize[1];
    caps.max_workgroup_size[2] = props.limits.maxComputeWorkGroupSize[2];
    caps.max_storage_buffer_range = props.limits.maxStorageBufferRange;
    caps.max_memory_allocation_count = props.limits.maxMemoryAllocationCount;
    caps.shared_memory_bytes = props.limits.maxComputeSharedMemorySize;

    if (g_instanceApiVersion >= VK_API_VERSION_1_2 && g_api.vkGetPhysicalDeviceFeatures2) {
        VkPhysicalDeviceVulkan12Features features12{};
        features12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
        VkPhysicalDeviceFeatures2 features2{};
        features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        features2.pNext = &features12;
        g_api.vkGetPhysicalDeviceFeatures2(physical, &features2);
        if (features12.shaderFloat16) {
            caps.capabilities |= HCS_CAP_FP16;
        }
        if (features12.shaderInt8) {
            caps.capabilities |= HCS_CAP_INT8;
        }
        /* V20-006: expose the timeline-semaphore capability instead of the unused
         * reserved bit; the flow master-clock mode is decided from the same query. */
        if (features12.timelineSemaphore) {
            caps.capabilities |= HCS_CAP_TIMELINE_SEMAPHORE;
        }
    }

    if (g_instanceApiVersion >= VK_API_VERSION_1_1 && g_api.vkGetPhysicalDeviceProperties2) {
        VkPhysicalDeviceSubgroupProperties subgroup{};
        subgroup.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES;
        VkPhysicalDeviceProperties2 props2{};
        props2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
        props2.pNext = &subgroup;
        g_api.vkGetPhysicalDeviceProperties2(physical, &props2);
        if ((subgroup.supportedStages & VK_SHADER_STAGE_COMPUTE_BIT) != 0 &&
            subgroup.subgroupSize > 0) {
            caps.capabilities |= HCS_CAP_SUBGROUP;
            caps.subgroup_size = subgroup.subgroupSize;
        }
    }

    VkPhysicalDeviceMemoryProperties memProps{};
    VkPhysicalDeviceMemoryBudgetPropertiesEXT budget{};
    bool hasBudget = false;
    if (queryMemoryBudget(physical, &memProps, &budget, &hasBudget)) {
        uint64_t usage = 0;
        caps.total_memory_bytes = heapTotals(memProps, &budget, hasBudget, &usage);
        if (hasBudget) {
            caps.capabilities |= HCS_CAP_MEMORY_BUDGET;
        }
        uint64_t budgetSum = 0;
        if (hasBudget) {
            for (uint32_t i = 0; i < memProps.memoryHeapCount; ++i) {
                if (memProps.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) {
                    budgetSum += budget.heapBudget[i];
                }
            }
        }
        device->budget_bytes = budgetSum > 0 ? budgetSum : caps.total_memory_bytes / 2;
    }
}

bool hasComputeQueue(VkPhysicalDevice physical, uint32_t* familyIndex)
{
    uint32_t count = 0;
    g_api.vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, nullptr);
    if (count == 0) {
        return false;
    }
    std::vector<VkQueueFamilyProperties> families(count);
    g_api.vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, families.data());
    for (uint32_t i = 0; i < count; ++i) {
        if ((families[i].queueFlags & VK_QUEUE_COMPUTE_BIT) != 0) {
            if (familyIndex) {
                *familyIndex = i;
            }
            return true;
        }
    }
    return false;
}

/* V20-007: timestamp validity for the compute queue family (0 = unsupported). */
uint32_t timestampValidBits(VkPhysicalDevice physical, uint32_t family)
{
    uint32_t count = 0;
    g_api.vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, nullptr);
    if (count == 0 || family >= count) {
        return 0;
    }
    std::vector<VkQueueFamilyProperties> families(count);
    g_api.vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, families.data());
    return families[family].timestampValidBits;
}

void populateDeviceRecord(hcs_device_t* device, VkPhysicalDevice physical, uint32_t index)
{
    device->backend = HCS_BACKEND_VULKAN;
    device->backend_index = index;
    device->native = reinterpret_cast<void*>(physical);
    device->id = (static_cast<uint64_t>(HCS_BACKEND_VULKAN) << 32) | (index + 1u);

    VkPhysicalDeviceProperties props{};
    g_api.vkGetPhysicalDeviceProperties(physical, &props);

    hcsDeviceInfo& info = device->info;
    info.struct_size = sizeof(info);
    info.backend = HCS_BACKEND_VULKAN;
    info.device_id = device->id;
    info.vendor_id = props.vendorID;
    info.device_number = props.deviceID;
    info.api_version = props.apiVersion;
    info.driver_version = props.driverVersion;
    std::snprintf(info.name, sizeof(info.name), "%s", props.deviceName);
    std::snprintf(info.vendor, sizeof(info.vendor), "%s", vkVendorName(props.vendorID));
    std::snprintf(info.driver_info, sizeof(info.driver_info),
                  "Vulkan %u.%u.%u, driver 0x%08x",
                  VK_VERSION_MAJOR(props.apiVersion), VK_VERSION_MINOR(props.apiVersion),
                  VK_VERSION_PATCH(props.apiVersion), props.driverVersion);

    switch (props.deviceType) {
    case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
        info.kind = HCS_DEVICE_KIND_INTEGRATED_GPU;
        info.flags |= HCS_DEVICE_FLAG_INTEGRATED;
        break;
    case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
        info.kind = HCS_DEVICE_KIND_DISCRETE_GPU;
        break;
    case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
        info.kind = HCS_DEVICE_KIND_VIRTUAL_GPU;
        break;
    default:
        info.kind = HCS_DEVICE_KIND_OTHER_GPU;
        break;
    }

    fillDeviceCapabilities(device, physical, props);

    uint32_t family = 0;
    if (hasComputeQueue(physical, &family)) {
        device->caps.compute_queue_count = 1;
    }

    device->score = 50;
    if (info.kind == HCS_DEVICE_KIND_DISCRETE_GPU) {
        device->score += 30;
    } else if (info.kind == HCS_DEVICE_KIND_INTEGRATED_GPU) {
        device->score += 10;
    }
    if (device->caps.capabilities & HCS_CAP_MEMORY_BUDGET) {
        device->score += 5;
    }
    if (device->caps.capabilities & HCS_CAP_SUBGROUP) {
        device->score += 3;
    }

    /* The backend requests kStorageBindingCount storage buffers at binding 0..N-1 and
     * kMaxPushConstants bytes of push constants. Vulkan only guarantees a minimum of 4
     * per-stage storage buffers and 128 bytes of push constants, so a device that exposes
     * fewer cannot run any HCSUDA kernel. Drop it from the usable set instead of failing
     * later at vkCreateDescriptorSetLayout / pipeline creation. The documented limits are
     * the only ones used here; no feature is assumed. */
    const VkPhysicalDeviceLimits& limits = props.limits;
    const uint32_t requestedBindings = static_cast<uint32_t>(kStorageBindingCount);
    const bool bindingsOk = limits.maxPerStageDescriptorStorageBuffers >= requestedBindings &&
                            limits.maxDescriptorSetStorageBuffers >= requestedBindings &&
                            limits.maxStorageBufferRange >= 16u;
    const bool pushOk = limits.maxPushConstantsSize >= kMaxPushConstants;
    if (!bindingsOk || !pushOk) {
        device->caps.compute_queue_count = 0;
        device->score = 0;
        std::fprintf(stderr,
                     "[hcs] device '%s' rejected: needs %u storage bindings and %u push-constant "
                     "bytes, driver reports %u/%u and %u\n",
                     info.name, requestedBindings, kMaxPushConstants,
                     limits.maxPerStageDescriptorStorageBuffers,
                     limits.maxDescriptorSetStorageBuffers, limits.maxPushConstantsSize);
    }
}

struct SpvBlob {
    const unsigned char* data;
    unsigned int size;
};

SpvBlob blobFor(KernelId id)
{
    switch (id) {
    case KernelId::VecAddF32: return {hcs_spv_vecadd, hcs_spv_vecadd_len};
    case KernelId::ScaleF32: return {hcs_spv_scale, hcs_spv_scale_len};
    case KernelId::ReduceSumF32: return {hcs_spv_reduce_sum, hcs_spv_reduce_sum_len};
    case KernelId::MatMulF32: return {hcs_spv_matmul, hcs_spv_matmul_len};
    case KernelId::ScanF32: return {hcs_spv_scan, hcs_spv_scan_len};
    case KernelId::TransposeF32: return {hcs_spv_transpose, hcs_spv_transpose_len};
    case KernelId::ReduceFinalF32: return {hcs_spv_reduce_final, hcs_spv_reduce_final_len};
    case KernelId::ScanAddOffsetsF32:
        return {hcs_spv_scan_add_offsets, hcs_spv_scan_add_offsets_len};
    case KernelId::HistogramU32: return {hcs_spv_histogram, hcs_spv_histogram_len};
    case KernelId::MatAddF32: return {hcs_spv_matadd, hcs_spv_matadd_len};
    case KernelId::MatSubF32: return {hcs_spv_matsub, hcs_spv_matsub_len};
    case KernelId::MatScaleF32: return {hcs_spv_matscale, hcs_spv_matscale_len};
    case KernelId::MatVecF32: return {hcs_spv_matvec, hcs_spv_matvec_len};
    case KernelId::GemmF32: return {hcs_spv_gemm, hcs_spv_gemm_len};
    case KernelId::DotF32: return {hcs_spv_dot, hcs_spv_dot_len};
    case KernelId::ReduceMaxF32: return {hcs_spv_reduce_max, hcs_spv_reduce_max_len};
    case KernelId::ReduceMaxFinalF32:
        return {hcs_spv_reduce_max_final, hcs_spv_reduce_max_final_len};
    case KernelId::ReduceMinF32: return {hcs_spv_reduce_min, hcs_spv_reduce_min_len};
    case KernelId::ReduceMinFinalF32:
        return {hcs_spv_reduce_min_final, hcs_spv_reduce_min_final_len};
    case KernelId::ClampF32: return {hcs_spv_clamp, hcs_spv_clamp_len};
    case KernelId::VecSubF32: return {hcs_spv_vecsub, hcs_spv_vecsub_len};
    case KernelId::VecMulF32: return {hcs_spv_vecmul, hcs_spv_vecmul_len};
    case KernelId::VecDivF32: return {hcs_spv_vecdiv, hcs_spv_vecdiv_len};
    case KernelId::FillF32: return {hcs_spv_fill, hcs_spv_fill_len};
    case KernelId::CopyF32: return {hcs_spv_copy, hcs_spv_copy_len};
    case KernelId::PlasmaRgbaU32: return {hcs_spv_plasma_rgba, hcs_spv_plasma_rgba_len};
    case KernelId::DequantQ8_0F32: return {hcs_spv_dequant_q8_0, hcs_spv_dequant_q8_0_len};
    case KernelId::DequantF16F32: return {hcs_spv_dequant_f16, hcs_spv_dequant_f16_len};
    case KernelId::GemvQ8_0F32: return {hcs_spv_gemv_q8_0, hcs_spv_gemv_q8_0_len};
    case KernelId::GemvF16F32: return {hcs_spv_gemv_f16, hcs_spv_gemv_f16_len};
    case KernelId::GemvQ8_0SplitF32: return {hcs_spv_gemv_q8_0_split, hcs_spv_gemv_q8_0_split_len};
    case KernelId::GemvF16SplitF32: return {hcs_spv_gemv_f16_split, hcs_spv_gemv_f16_split_len};
    case KernelId::DequantQ4_0F32: return {hcs_spv_dequant_q4_0, hcs_spv_dequant_q4_0_len};
    case KernelId::GemvQ4_0SplitF32: return {hcs_spv_gemv_q4_0_split, hcs_spv_gemv_q4_0_split_len};
    case KernelId::DequantQ6_KF32: return {hcs_spv_dequant_q6_k, hcs_spv_dequant_q6_k_len};
    default: return {nullptr, 0};
    }
}

struct PendingSubmission {
    VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
    VkFence fence = VK_NULL_HANDLE;
    VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
    /* Timeline mode (V20-006): when timeline_ is non-null, `fence` stays null and
     * completion is observed by waiting for timelineValue_ on the semaphore. */
    VkSemaphore timeline = VK_NULL_HANDLE;
    uint64_t timelineValue = 0;
};

/* A flow owns the fences of all submissions made through it. Completion is a monotone
 * counter; HEvent waits against that counter without needing a second Vulkan object.
 * V20-006: when the device exposes Vulkan 1.2 timelineSemaphore, the flow switches to
 * a monotone timeline semaphore as the master clock (host signal/wait replaces fence
 * polling; the per-submit memory barrier stays mandatory). Without the capability the
 * proven fence path is used unchanged. */
class VulkanFlow final : public BackendFlow {
public:
    VulkanFlow(VkDevice device, std::function<void(const PendingSubmission&)> release,
               bool timelineCapable = false)
        : device_(device), release_(std::move(release)), timelineCapable_(timelineCapable)
    {
        if (timelineCapable_ && device_) {
            VkSemaphoreTypeCreateInfo typeInfo{};
            typeInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
            typeInfo.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
            typeInfo.initialValue = 0;
            VkSemaphoreCreateInfo info{};
            info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
            info.pNext = &typeInfo;
            if (g_api.vkCreateSemaphore(device_, &info, nullptr, &timeline_) == VK_SUCCESS) {
                timelineValue_.store(0, std::memory_order_release);
            } else {
                timeline_ = VK_NULL_HANDLE; /* silent fallback to fences */
                timelineCapable_ = false;
            }
        }
    }

    ~VulkanFlow() override { detach(); }

    bool usesTimeline() const { return timeline_ != VK_NULL_HANDLE; }
    VkSemaphore timelineSemaphore() const { return timeline_; }
    uint64_t nextTimelineValue() { return timelineValue_.fetch_add(1, std::memory_order_relaxed) + 1; }

    void attach(PendingSubmission item)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (active_) {
            pending_.push_back(item);
        } else {
            release_(item);
        }
    }

    hcsResult synchronize(uint64_t timeout_ns) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!active_ || !device_) {
            return fail(HCS_E_NOT_INITIALIZED, "vulkan.flowSync", "flow is detached");
        }
        if (timeline_ != VK_NULL_HANDLE) {
            /* Timeline mode: wait ONCE for the highest signaled submit value. The
             * monotone counter makes every earlier value implicitly complete. */
            const uint64_t target = timelineValue_.load(std::memory_order_acquire);
            if (target == 0) {
                return HCS_SUCCESS;
            }
            VkSemaphoreWaitInfo waitInfo{};
            waitInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO;
            waitInfo.semaphoreCount = 1;
            waitInfo.pSemaphores = &timeline_;
            waitInfo.pValues = &target;
            const VkResult vk = g_api.vkWaitSemaphores(device_, &waitInfo, timeout_ns);
            if (vk == VK_TIMEOUT) {
                return fail(HCS_E_TIMEOUT, "vulkan.flowSync", "timeline wait timed out");
            }
            if (vk != VK_SUCCESS) {
                return mapVkResult(vk, "vulkan.flowSync");
            }
            const uint64_t finished = pending_.size();
            for (const auto& item : pending_) {
                release_(item);
            }
            pending_.clear();
            completed_.fetch_add(finished, std::memory_order_release);
            return HCS_SUCCESS;
        }
        /* Wait in bounded batches: some drivers return VK_ERROR_UNKNOWN for very large
         * fence counts even though the specification allows them. */
        constexpr size_t kBatch = 64;
        for (size_t base = 0; base < pending_.size(); base += kBatch) {
            std::vector<VkFence> fences;
            const size_t end = std::min(pending_.size(), base + kBatch);
            fences.reserve(end - base);
            for (size_t i = base; i < end; ++i) {
                fences.push_back(pending_[i].fence);
            }
            if (!fences.empty()) {
                const VkResult vk = g_api.vkWaitForFences(
                    device_, static_cast<uint32_t>(fences.size()), fences.data(), VK_TRUE,
                    timeout_ns);
                if (vk == VK_TIMEOUT) {
                    return fail(HCS_E_TIMEOUT, "vulkan.flowSync", "fence wait timed out");
                }
                if (vk != VK_SUCCESS) {
                    return mapVkResult(vk, "vulkan.flowSync");
                }
            }
        }
        const uint64_t finished = pending_.size();
        for (const auto& item : pending_) {
            release_(item);
        }
        pending_.clear();
        completed_.fetch_add(finished, std::memory_order_release);
        return HCS_SUCCESS;
    }

    uint64_t completed() const override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        uint64_t ready = completed_.load(std::memory_order_acquire);
        if (timeline_ != VK_NULL_HANDLE) {
            /* Host-side timeline value query: signal with value 0 is illegal, so we
             * read progress via a 0-timeout wait on the current target value. */
            const uint64_t target = timelineValue_.load(std::memory_order_acquire);
            if (target == 0) {
                return ready;
            }
            VkSemaphoreWaitInfo waitInfo{};
            waitInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO;
            waitInfo.semaphoreCount = 1;
            waitInfo.pSemaphores = &timeline_;
            waitInfo.pValues = &target;
            const VkResult vk = g_api.vkWaitSemaphores(device_, &waitInfo, 0);
            if (vk == VK_SUCCESS) {
                ready += pending_.size();
                lost_.store(false, std::memory_order_release);
            } else if (vk == VK_ERROR_DEVICE_LOST) {
                lost_.store(true, std::memory_order_release);
            }
            return ready;
        }
        /* Submissions on one queue complete in submission order, so the count of ready
         * fences is a prefix. This lets HEvent wait without an explicit flow sync. */
        for (const auto& item : pending_) {
            const VkResult vk = g_api.vkGetFenceStatus(device_, item.fence);
            if (vk == VK_ERROR_DEVICE_LOST) {
                lost_.store(true, std::memory_order_release);
                break;
            }
            if (vk != VK_SUCCESS) {
                break;
            }
            ++ready;
        }
        return ready;
    }

    bool isDeviceLost() const override { return lost_.load(std::memory_order_acquire); }

    /* Called only while the owning context holds its mutex and has waited for device idle. */
    void dropPendingAfterPoolReset()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        pending_.clear();
    }

    void detach()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!active_) {
            return;
        }
        if (timeline_ != VK_NULL_HANDLE && device_) {
            /* Timeline mode: drain by waiting for the last signaled value. */
            const uint64_t target = timelineValue_.load(std::memory_order_acquire);
            if (target > 0) {
                VkSemaphoreWaitInfo waitInfo{};
                waitInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO;
                waitInfo.semaphoreCount = 1;
                waitInfo.pSemaphores = &timeline_;
                waitInfo.pValues = &target;
                g_api.vkWaitSemaphores(device_, &waitInfo, UINT64_MAX);
            }
            g_api.vkDestroySemaphore(device_, timeline_, nullptr);
            timeline_ = VK_NULL_HANDLE;
        } else if (device_ && !pending_.empty()) {
            std::vector<VkFence> fences;
            fences.reserve(pending_.size());
            for (const auto& item : pending_) {
                fences.push_back(item.fence);
            }
            g_api.vkWaitForFences(device_, static_cast<uint32_t>(fences.size()), fences.data(),
                                  VK_TRUE, UINT64_MAX);
        }
        for (const auto& item : pending_) {
            release_(item);
        }
        pending_.clear();
        active_ = false;
        device_ = VK_NULL_HANDLE;
    }

private:
    VkDevice device_ = VK_NULL_HANDLE;
    std::function<void(const PendingSubmission&)> release_;
    std::vector<PendingSubmission> pending_;
    mutable std::mutex mutex_;
    std::atomic<uint64_t> completed_{0};
    std::atomic<uint64_t> timelineValue_{0};
    VkSemaphore timeline_ = VK_NULL_HANDLE;
    bool timelineCapable_ = false;
    mutable std::atomic<bool> lost_{false};
    bool active_ = true;
};

class VulkanContext final : public BackendContext {
public:
    struct StagingSlot {
        VkBuffer buffer = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        void* mapped = nullptr;
        uint64_t capacity = 0;
    };

    VulkanContext(hcs_device_t* device, uint64_t memoryCap)
        : deviceRecord_(device), memoryCap_(memoryCap)
    {
    }

    ~VulkanContext() override { destroy(); }

    const char* name() const override { return "vulkan"; }

    bool init()
    {
        physical_ = reinterpret_cast<VkPhysicalDevice>(deviceRecord_->native);
        if (!physical_ || g_instance == VK_NULL_HANDLE) {
            fail(HCS_E_NO_DEVICE, "vulkan.init", "no usable Vulkan physical device");
            return false;
        }
        if (!hasComputeQueue(physical_, &queueFamily_)) {
            fail(HCS_E_UNSUPPORTED_FEATURE, "vulkan.init",
                 "device has no compute-capable queue family");
            return false;
        }
        timestampValidBits_ = timestampValidBits(physical_, queueFamily_);
        {
            /* V20-008: a device with a DEVICE_LOCAL memory type that is NOT host-visible
             * (discrete-style) gets device-local storage buffers plus staging transfers.
             * UMA devices keep the direct host-visible path. */
            VkPhysicalDeviceMemoryProperties memProps{};
            g_api.vkGetPhysicalDeviceMemoryProperties(physical_, &memProps);
            for (uint32_t i = 0; i < memProps.memoryTypeCount; ++i) {
                const VkMemoryPropertyFlags flags = memProps.memoryTypes[i].propertyFlags;
                if ((flags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) != 0 &&
                    (flags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) == 0) {
                    preferDeviceLocal_ = true;
                    break;
                }
            }
            /* Test switch: force the staging path on UMA devices so it stays covered.
             * Device-local types exist there too, just host-visible as well. */
            if (std::getenv("HCS_VK_FORCE_DEVICE_LOCAL") != nullptr) {
                preferDeviceLocal_ = true;
            }
        }

        const float priority = 1.0f;
        VkDeviceQueueCreateInfo queueInfo{};
        queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueInfo.queueFamilyIndex = queueFamily_;
        queueInfo.queueCount = 1;
        queueInfo.pQueuePriorities = &priority;

        VkPhysicalDeviceFeatures features{};
        VkDeviceCreateInfo deviceInfo{};
        deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        deviceInfo.queueCreateInfoCount = 1;
        deviceInfo.pQueueCreateInfos = &queueInfo;
        deviceInfo.pEnabledFeatures = &features;

        /* V20-006: enable the Vulkan 1.2 timelineSemaphore feature when available.
         * Requires a 1.2 instance AND the queried device feature; otherwise the
         * proven fence path runs unchanged (fail-closed capability gating). */
        timelineCapable_ = false;
        VkPhysicalDeviceVulkan12Features vulkan12{};
        vulkan12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
        if (g_instanceApiVersion >= VK_API_VERSION_1_2 && g_api.vkGetPhysicalDeviceFeatures2) {
            VkPhysicalDeviceFeatures2 features2{};
            features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
            features2.pNext = &vulkan12;
            g_api.vkGetPhysicalDeviceFeatures2(physical_, &features2);
            if (vulkan12.timelineSemaphore == VK_TRUE) {
                timelineCapable_ = true;
                deviceInfo.pNext = &vulkan12;
            }
        }

        VkResult result =
            g_api.vkCreateDevice(physical_, &deviceInfo, nullptr, &device_);
        if (result != VK_SUCCESS) {
            mapVkResult(result, "vulkan.createDevice");
            return false;
        }
        if (!g_api.loadDevice(device_)) {
            auto destroy = reinterpret_cast<PFN_vkDestroyDevice>(
                g_api.vkGetDeviceProcAddr(device_, "vkDestroyDevice"));
            if (destroy) {
                destroy(device_, nullptr);
            }
            device_ = VK_NULL_HANDLE;
            fail(HCS_E_INTERNAL, "vulkan.loadDevice",
                 "required Vulkan device functions are unavailable");
            return false;
        }
        g_api.vkGetDeviceQueue(device_, queueFamily_, 0, &queue_);

        VkPhysicalDeviceProperties properties{};
        g_api.vkGetPhysicalDeviceProperties(physical_, &properties);
        std::copy_n(properties.limits.maxComputeWorkGroupCount, 3, maxWorkgroupCount_);
        cacheKey_ = pipelineCacheKey(properties);
        std::vector<unsigned char> initialData;
        VkPipelineCacheCreateInfo cacheInfo{};
        cacheInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
        if (loadPipelineCache(pipelineCacheDir(), cacheKey_, &initialData) &&
            !initialData.empty()) {
            cacheInfo.pInitialData = initialData.data();
            cacheInfo.initialDataSize = initialData.size();
        }
        if (g_api.vkCreatePipelineCache(device_, &cacheInfo, nullptr, &pipelineCache_) !=
            VK_SUCCESS) {
            pipelineCache_ = VK_NULL_HANDLE; /* optional: continue without a cache */
        }

        VkCommandPoolCreateInfo poolInfo{};
        poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        poolInfo.queueFamilyIndex = queueFamily_;
        if (g_api.vkCreateCommandPool(device_, &poolInfo, nullptr, &commandPool_) !=
            VK_SUCCESS) {
            fail(HCS_E_INTERNAL, "vulkan.createCommandPool", "command pool creation failed");
            return false;
        }

        VkCommandBufferAllocateInfo alloc{};
        alloc.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        alloc.commandPool = commandPool_;
        alloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        alloc.commandBufferCount = 1;
        if (g_api.vkAllocateCommandBuffers(device_, &alloc, &commandBuffer_) != VK_SUCCESS) {
            fail(HCS_E_INTERNAL, "vulkan.allocateCommandBuffers",
                 "command buffer allocation failed");
            return false;
        }

        if (!createDescriptorLayouts()) {
            return false;
        }

        VkFenceCreateInfo fenceInfo{};
        fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        if (g_api.vkCreateFence(device_, &fenceInfo, nullptr, &fence_) != VK_SUCCESS) {
            fail(HCS_E_INTERNAL, "vulkan.createFence", "fence creation failed");
            return false;
        }

        if (memoryCap_ == 0) {
            const uint64_t budget = deviceRecord_->budget_bytes;
            memoryCap_ = budget > 0 ? (budget / 4) * 3 : (uint64_t{1} << 30);
            /* Never claim or consume an unbounded amount on an UMA device. */
            if (memoryCap_ > (uint64_t{6} << 30)) {
                memoryCap_ = (uint64_t{6} << 30);
            }
        }
        return true;
    }

    hcsResult createBuffer(hcs_buffer_t* buffer) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!device_) {
            return fail(HCS_E_NOT_INITIALIZED, "vulkan.bufferCreate", "context is not ready");
        }

        VkBufferCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        info.size = buffer->size;
        info.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT |
                     VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        VkBuffer vkBuffer = VK_NULL_HANDLE;
        VkResult result = g_api.vkCreateBuffer(device_, &info, nullptr, &vkBuffer);
        if (result != VK_SUCCESS) {
            return mapVkResult(result, "vulkan.bufferCreate");
        }

        VkMemoryRequirements requirements{};
        g_api.vkGetBufferMemoryRequirements(device_, vkBuffer, &requirements);
        if (requirements.size > memoryCap_ - allocated_) {
            g_api.vkDestroyBuffer(device_, vkBuffer, nullptr);
            return fail(HCS_E_OUT_OF_MEMORY, "vulkan.bufferCreate",
                        "allocation would exceed the configured memory cap");
        }

        VkPhysicalDeviceMemoryProperties memProps{};
        g_api.vkGetPhysicalDeviceMemoryProperties(physical_, &memProps);
        uint32_t typeIndex = UINT32_MAX;
        bool hostVisibleType = false;
        if (preferDeviceLocal_) {
            /* Discrete-style: device-local first (preferred), required flags only. */
            typeIndex = findMemoryType(memProps, requirements.memoryTypeBits,
                                       VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        }
        if (typeIndex == UINT32_MAX || !preferDeviceLocal_) {
            const uint32_t hostType = findMemoryType(
                memProps, requirements.memoryTypeBits,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
            if (hostType != UINT32_MAX) {
                typeIndex = hostType;
                hostVisibleType = true;
            }
        }
        if (typeIndex == UINT32_MAX) {
            g_api.vkDestroyBuffer(device_, vkBuffer, nullptr);
            return fail(HCS_E_UNSUPPORTED_FEATURE, "vulkan.bufferCreate",
                        "no suitable memory type available");
        }

        VkMemoryAllocateInfo alloc{};
        alloc.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        alloc.allocationSize = requirements.size;
        alloc.memoryTypeIndex = typeIndex;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        result = g_api.vkAllocateMemory(device_, &alloc, nullptr, &memory);
        if (result != VK_SUCCESS) {
            g_api.vkDestroyBuffer(device_, vkBuffer, nullptr);
            return mapVkResult(result, "vulkan.allocateMemory");
        }
        result = g_api.vkBindBufferMemory(device_, vkBuffer, memory, 0);
        if (result != VK_SUCCESS) {
            g_api.vkFreeMemory(device_, memory, nullptr);
            g_api.vkDestroyBuffer(device_, vkBuffer, nullptr);
            return mapVkResult(result, "vulkan.bindBufferMemory");
        }

        void* mapped = nullptr;
        if (hostVisibleType) {
            result = g_api.vkMapMemory(device_, memory, 0, VK_WHOLE_SIZE, 0, &mapped);
            if (result != VK_SUCCESS) {
                g_api.vkFreeMemory(device_, memory, nullptr);
                g_api.vkDestroyBuffer(device_, vkBuffer, nullptr);
                return mapVkResult(result, "vulkan.mapMemory");
            }
        }

        buffer->vk_buffer = reinterpret_cast<void*>(vkBuffer);
        buffer->vk_memory = reinterpret_cast<void*>(memory);
        buffer->vk_allocation_size = requirements.size;
        buffer->host = mapped;
        allocated_ += requirements.size;
        return HCS_SUCCESS;
    }

    /* V20-008: staging ring for device-local buffers (round-robin, grows per slot).
     * Transfers are synchronous one-shot submits; the documented V1 contract already
     * treats upload/download as completed on return. */
    StagingSlot* stagingFor(uint64_t size)
    {
        StagingSlot& slot = staging_[stagingSlot_++ % kStagingSlots];
        if (slot.capacity >= size && slot.buffer != VK_NULL_HANDLE) {
            return &slot;
        }
        if (slot.buffer) {
            g_api.vkDestroyBuffer(device_, slot.buffer, nullptr);
            slot.buffer = VK_NULL_HANDLE;
        }
        if (slot.mapped) {
            g_api.vkUnmapMemory(device_, slot.memory);
            slot.mapped = nullptr;
        }
        if (slot.memory) {
            g_api.vkFreeMemory(device_, slot.memory, nullptr);
            slot.memory = VK_NULL_HANDLE;
        }
        VkBufferCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        info.size = size;
        info.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        if (g_api.vkCreateBuffer(device_, &info, nullptr, &slot.buffer) != VK_SUCCESS) {
            slot.buffer = VK_NULL_HANDLE;
            return nullptr;
        }
        VkMemoryRequirements requirements{};
        g_api.vkGetBufferMemoryRequirements(device_, slot.buffer, &requirements);
        VkPhysicalDeviceMemoryProperties memProps{};
        g_api.vkGetPhysicalDeviceMemoryProperties(physical_, &memProps);
        const uint32_t type = findMemoryType(
            memProps, requirements.memoryTypeBits,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        if (type == UINT32_MAX) {
            return nullptr;
        }
        VkMemoryAllocateInfo alloc{};
        alloc.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        alloc.allocationSize = requirements.size;
        alloc.memoryTypeIndex = type;
        if (g_api.vkAllocateMemory(device_, &alloc, nullptr, &slot.memory) != VK_SUCCESS) {
            return nullptr;
        }
        if (g_api.vkBindBufferMemory(device_, slot.buffer, slot.memory, 0) != VK_SUCCESS) {
            return nullptr;
        }
        if (g_api.vkMapMemory(device_, slot.memory, 0, VK_WHOLE_SIZE, 0, &slot.mapped) !=
            VK_SUCCESS) {
            slot.mapped = nullptr;
            return nullptr;
        }
        slot.capacity = size;
        return &slot;
    }

    hcsResult stagingTransfer(hcs_buffer_t* buffer, uint64_t offset, const void* src,
                              void* dst, uint64_t size, bool toDevice)
    {
        StagingSlot* slot = stagingFor(size);
        if (!slot) {
            return fail(HCS_E_OUT_OF_MEMORY, "vulkan.staging",
                        "staging buffer allocation failed");
        }
        auto vkTarget = reinterpret_cast<VkBuffer>(buffer->vk_buffer);
        if (toDevice) {
            std::memcpy(slot->mapped, src, static_cast<size_t>(size));
        }
        VkCommandBufferBeginInfo begin{};
        begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        VkResult vk = g_api.vkBeginCommandBuffer(commandBuffer_, &begin);
        if (vk != VK_SUCCESS) {
            return mapVkResult(vk, "vulkan.staging.begin");
        }
        VkBufferCopy region{};
        region.srcOffset = 0;
        region.dstOffset = offset;
        region.size = size;
        if (toDevice) {
            g_api.vkCmdCopyBuffer(commandBuffer_, slot->buffer, vkTarget, 1, &region);
        } else {
            region.dstOffset = 0;
            region.srcOffset = offset;
            g_api.vkCmdCopyBuffer(commandBuffer_, vkTarget, slot->buffer, 1, &region);
        }
        VkMemoryBarrier barrier{};
        barrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = toDevice ? (VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT)
                                         : VK_ACCESS_HOST_READ_BIT;
        g_api.vkCmdPipelineBarrier(commandBuffer_, VK_PIPELINE_STAGE_TRANSFER_BIT,
                                   toDevice ? VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT
                                            : VK_PIPELINE_STAGE_HOST_BIT,
                                   0, 1, &barrier, 0, nullptr, 0, nullptr);
        vk = g_api.vkEndCommandBuffer(commandBuffer_);
        if (vk != VK_SUCCESS) {
            return mapVkResult(vk, "vulkan.staging.end");
        }
        VkSubmitInfo submit{};
        submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submit.commandBufferCount = 1;
        submit.pCommandBuffers = &commandBuffer_;
        vk = g_api.vkResetFences(device_, 1, &fence_);
        if (vk == VK_SUCCESS) {
            vk = g_api.vkQueueSubmit(queue_, 1, &submit, fence_);
        }
        if (vk == VK_SUCCESS) {
            vk = g_api.vkWaitForFences(device_, 1, &fence_, VK_TRUE, UINT64_MAX);
        }
        if (vk != VK_SUCCESS) {
            return mapVkResult(vk, "vulkan.staging.submit");
        }
        if (!toDevice) {
            std::memcpy(dst, slot->mapped, static_cast<size_t>(size));
        }
        return HCS_SUCCESS;
    }

    hcsResult uploadBuffer(hcs_buffer_t* buffer, uint64_t offset, const void* src,
                           uint64_t size) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!device_) {
            return HCS_E_NOT_INITIALIZED;
        }
        if (buffer->host) {
            std::memcpy(static_cast<uint8_t*>(buffer->host) + offset, src,
                        static_cast<size_t>(size));
            return HCS_SUCCESS;
        }
        return stagingTransfer(buffer, offset, src, nullptr, size, true);
    }

    hcsResult downloadBuffer(hcs_buffer_t* buffer, uint64_t offset, void* dst,
                             uint64_t size) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!device_) {
            return HCS_E_NOT_INITIALIZED;
        }
        if (buffer->host) {
            std::memcpy(dst, static_cast<uint8_t*>(buffer->host) + offset,
                        static_cast<size_t>(size));
            return HCS_SUCCESS;
        }
        return stagingTransfer(buffer, offset, nullptr, dst, size, false);
    }

    void destroyBuffer(hcs_buffer_t* buffer) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto vkBuffer = reinterpret_cast<VkBuffer>(buffer->vk_buffer);
        auto memory = reinterpret_cast<VkDeviceMemory>(buffer->vk_memory);
        if (device_) {
            if (buffer->host && memory) {
                g_api.vkUnmapMemory(device_, memory);
            }
            if (vkBuffer) {
                g_api.vkDestroyBuffer(device_, vkBuffer, nullptr);
            }
            if (memory) {
                g_api.vkFreeMemory(device_, memory, nullptr);
                allocated_ -= buffer->vk_allocation_size;
            }
        }
        buffer->vk_buffer = nullptr;
        buffer->vk_memory = nullptr;
        buffer->vk_allocation_size = 0;
        buffer->host = nullptr;
    }

    std::unique_ptr<BackendFlow> createFlow(hcs_flow_t* flow) override
    {
        /* V20-006: opt the flow into timeline mode only when the device exposes the
         * Vulkan 1.2 timelineSemaphore feature (queried at init, see timelineCapable_). */
        auto impl = std::make_unique<VulkanFlow>(
            device_, [this](const PendingSubmission& item) { releaseSubmission(item); },
            timelineCapable_);
        std::lock_guard<std::mutex> lock(mutex_);
        flows_.push_back({flow, impl.get()});
        return impl;
    }

    void destroyFlow(hcs_flow_t* flow) override
    {
        /* The hcs_flow_t object itself is being destroyed; drop the registration so the
         * context never touches a dangling pointer at shutdown. Its BackendFlow impl still
         * drains any in-flight work in its own destructor. */
        std::lock_guard<std::mutex> lock(mutex_);
        flows_.erase(std::remove_if(flows_.begin(), flows_.end(),
                                    [flow](const auto& entry) { return entry.first == flow; }),
                     flows_.end());
    }

    void releaseSubmission(const PendingSubmission& item)
    {
        if (!device_) {
            return;
        }
        if (item.fence) {
            g_api.vkDestroyFence(device_, item.fence, nullptr);
        }
        if (item.descriptorSet) {
            g_api.vkFreeDescriptorSets(device_, descriptorPool_, 1, &item.descriptorSet);
        }
        if (item.commandBuffer) {
            g_api.vkFreeCommandBuffers(device_, commandPool_, 1, &item.commandBuffer);
        }
    }

    hcsResult dispatch(hcs_kernel_t* kernel, const hcsDispatchDesc* desc,
                       hcsFlow flow) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!device_) {
            return fail(HCS_E_NOT_INITIALIZED, "vulkan.dispatch", "context is not ready");
        }
        if (desc->buffer_count > hcs::kStorageBindingCount) {
            return fail(HCS_E_INVALID_ARGUMENT, "vulkan.dispatch",
                        "at most " + std::to_string(hcs::kStorageBindingCount) +
                            " storage buffers are supported");
        }
        const uint32_t groups[] = {desc->group_count_x, desc->group_count_y, desc->group_count_z};
        for (size_t axis = 0; axis < std::size(groups); ++axis) {
            if (groups[axis] > maxWorkgroupCount_[axis]) {
                return fail(HCS_E_INVALID_ARGUMENT, "vulkan.dispatch",
                            "workgroup count exceeds Vulkan limit on axis " +
                                std::to_string(axis) + " (max " +
                                std::to_string(maxWorkgroupCount_[axis]) + ")");
            }
        }
        if (desc->push_constants_size % sizeof(uint32_t) != 0) {
            return fail(HCS_E_INVALID_ARGUMENT, "vulkan.dispatch",
                        "Vulkan push constant size must be a multiple of 4 bytes");
        }
        if (kernel->def && kernel->def->id == KernelId::HistogramU32 &&
            desc->group_count_x != 1) {
            return fail(HCS_E_INVALID_ARGUMENT, "vulkan.dispatch.histogram",
                        "histogram uses a single workgroup to avoid a bin-reset race");
        }
        for (uint32_t i = 0; i < desc->buffer_count; ++i) {
            if (!desc->buffers[i]->vk_buffer) {
                return fail(HCS_E_INVALID_ARGUMENT, "vulkan.dispatch",
                            "buffer has no Vulkan storage binding");
            }
            if (desc->buffers[i]->size > deviceRecord_->caps.max_storage_buffer_range) {
                return fail(HCS_E_INVALID_ARGUMENT, "vulkan.dispatch",
                            "storage buffer at binding " + std::to_string(i) +
                                " exceeds the device's maximum storage buffer range");
            }
        }

        VkPipeline pipeline = VK_NULL_HANDLE;
        hcsResult result = pipelineFor(kernel, &pipeline);
        if (result != HCS_SUCCESS) {
            return result;
        }

        VkCommandBufferAllocateInfo commandAlloc{};
        commandAlloc.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        commandAlloc.commandPool = commandPool_;
        commandAlloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        commandAlloc.commandBufferCount = 1;
        VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
        VkResult vk = g_api.vkAllocateCommandBuffers(device_, &commandAlloc, &commandBuffer);
        if (vk != VK_SUCCESS) {
            return mapVkResult(vk, "vulkan.allocateCommandBuffer");
        }

        VkDescriptorSetAllocateInfo setInfo{};
        setInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        setInfo.descriptorPool = descriptorPool_;
        setInfo.descriptorSetCount = 1;
        setInfo.pSetLayouts = &descriptorLayout_;
        VkDescriptorSet set = VK_NULL_HANDLE;
        vk = g_api.vkAllocateDescriptorSets(device_, &setInfo, &set);
        if (vk != VK_SUCCESS) {
            /* No in-flight set is ever reset; if the pool fills up, wait for the device,
             * reset it once, and retry. Never disturb a submission that is still reading. */
            g_api.vkDeviceWaitIdle(device_);
            g_api.vkResetDescriptorPool(device_, descriptorPool_, 0);
            for (auto& entry : flows_) {
                entry.second->dropPendingAfterPoolReset();
            }
            vk = g_api.vkAllocateDescriptorSets(device_, &setInfo, &set);
            if (vk != VK_SUCCESS) {
                g_api.vkFreeCommandBuffers(device_, commandPool_, 1, &commandBuffer);
                return mapVkResult(vk, "vulkan.allocateDescriptorSet");
            }
        }

        VkDescriptorBufferInfo bufferInfos[hcs::kStorageBindingCount]{};
        VkWriteDescriptorSet writes[hcs::kStorageBindingCount]{};
        for (uint32_t i = 0; i < desc->buffer_count; ++i) {
            bufferInfos[i].buffer = reinterpret_cast<VkBuffer>(desc->buffers[i]->vk_buffer);
            bufferInfos[i].offset = 0;
            bufferInfos[i].range = VK_WHOLE_SIZE;
            writes[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            writes[i].dstSet = set;
            writes[i].dstBinding = i;
            writes[i].descriptorCount = 1;
            writes[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            writes[i].pBufferInfo = &bufferInfos[i];
        }
        if (desc->buffer_count > 0) {
            g_api.vkUpdateDescriptorSets(device_, desc->buffer_count, writes, 0, nullptr);
        }

        VkCommandBufferBeginInfo begin{};
        begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        vk = g_api.vkBeginCommandBuffer(commandBuffer, &begin);
        if (vk != VK_SUCCESS) {
            releaseSubmission({commandBuffer, VK_NULL_HANDLE, set});
            return mapVkResult(vk, "vulkan.beginCommandBuffer");
        }
        g_api.vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        if (desc->buffer_count > 0) {
            g_api.vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE,
                                          pipelineLayout_, 0, 1, &set, 0, nullptr);
        }
        if (desc->push_constants_size > 0) {
            g_api.vkCmdPushConstants(commandBuffer, pipelineLayout_,
                                     VK_SHADER_STAGE_COMPUTE_BIT, 0,
                                     desc->push_constants_size, desc->push_constants);
        }
        /* V20-007: bracket the dispatch on the GPU timeline when timing is enabled.
         * Slot ring keeps earlier in-flight queries intact; the barrier below stays
         * outside the measured span only logically, both writes are cheap. */
        if (gpuTiming_ && g_api.vkCmdWriteTimestamp) {
            VkQueryPool pool = timestampPools_[timestampSlot_ % kTimestampSlots];
            if (pool != VK_NULL_HANDLE) {
                g_api.vkCmdResetQueryPool(commandBuffer, pool, 0, 2);
                g_api.vkCmdWriteTimestamp(commandBuffer,
                                          VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, pool, 0);
            }
        }
        g_api.vkCmdDispatch(commandBuffer, desc->group_count_x, desc->group_count_y,
                            desc->group_count_z);
        /* Queue submission order alone does not make shader writes visible to later
         * dispatches or the host. The fence still controls when the host may read. */
        VkMemoryBarrier memoryBarrier{};
        memoryBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        memoryBarrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        memoryBarrier.dstAccessMask =
            VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_HOST_READ_BIT;
        g_api.vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                                   VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_HOST_BIT,
                                   0, 1, &memoryBarrier, 0, nullptr, 0, nullptr);
        if (gpuTiming_ && g_api.vkCmdWriteTimestamp) {
            VkQueryPool pool = timestampPools_[timestampSlot_ % kTimestampSlots];
            if (pool != VK_NULL_HANDLE) {
                g_api.vkCmdWriteTimestamp(commandBuffer, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                                          pool, 1);
                ++timestampSlot_;
            }
        }
        vk = g_api.vkEndCommandBuffer(commandBuffer);
        if (vk != VK_SUCCESS) {
            releaseSubmission({commandBuffer, VK_NULL_HANDLE, set});
            return mapVkResult(vk, "vulkan.endCommandBuffer");
        }

        /* V20-006: timeline-capable flows signal the monotone flow timeline instead of
         * creating a per-submit fence. The memory barrier above stays mandatory â€” the
         * timeline only orders execution, it does not make shader writes visible. */
        VulkanFlow* targetFlow = flow && flow->impl
                                     ? dynamic_cast<VulkanFlow*>(flow->impl.get())
                                     : nullptr;
        VkSemaphore signalSemaphore = VK_NULL_HANDLE;
        uint64_t signalValue = 0;
        VkFence fence = VK_NULL_HANDLE;
        if (targetFlow && targetFlow->usesTimeline()) {
            signalSemaphore = targetFlow->timelineSemaphore();
            signalValue = targetFlow->nextTimelineValue();
        } else {
            VkFenceCreateInfo fenceInfo{};
            fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
            vk = g_api.vkCreateFence(device_, &fenceInfo, nullptr, &fence);
            if (vk != VK_SUCCESS) {
                releaseSubmission({commandBuffer, VK_NULL_HANDLE, set});
                return mapVkResult(vk, "vulkan.createFence");
            }
        }

        VkSubmitInfo submit{};
        submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submit.commandBufferCount = 1;
        submit.pCommandBuffers = &commandBuffer;
        VkSemaphore signalSemaphores[1] = {signalSemaphore};
        /* Legacy vkQueueSubmit transmits timeline VALUES only through
         * VkTimelineSemaphoreSubmitInfo; without it the signal defaults to 0 and a
         * wait for value N would never complete. */
        VkTimelineSemaphoreSubmitInfo timelineSubmit{};
        timelineSubmit.sType = VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO;
        if (signalSemaphore != VK_NULL_HANDLE) {
            submit.signalSemaphoreCount = 1;
            submit.pSignalSemaphores = signalSemaphores;
            timelineSubmit.waitSemaphoreValueCount = 0;
            timelineSubmit.signalSemaphoreValueCount = 1;
            timelineSubmit.pSignalSemaphoreValues = &signalValue;
            submit.pNext = &timelineSubmit;
        }
        vk = g_api.vkQueueSubmit(queue_, 1, &submit, fence);
        if (vk != VK_SUCCESS) {
            if (fence != VK_NULL_HANDLE) {
                g_api.vkDestroyFence(device_, fence, nullptr);
            }
            g_api.vkFreeDescriptorSets(device_, descriptorPool_, 1, &set);
            g_api.vkFreeCommandBuffers(device_, commandPool_, 1, &commandBuffer);
            return mapVkResult(vk, "vulkan.queueSubmit");
        }

        PendingSubmission item{commandBuffer, fence, set, signalSemaphore, signalValue};
        if (targetFlow) {
            targetFlow->attach(item);
            return HCS_SUCCESS; /* asynchronous: completion is observed via the flow */
        }
        /* No flow supplied: preserve the original synchronous semantics. */
        vk = g_api.vkWaitForFences(device_, 1, &fence, VK_TRUE, UINT64_MAX);
        if (vk != VK_SUCCESS) {
            releaseSubmission(item);
            return mapVkResult(vk, "vulkan.waitForFence");
        }
        releaseSubmission(item);
        return HCS_SUCCESS;
    }

    hcsResult synchronize() override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!device_) {
            return HCS_E_NOT_INITIALIZED;
        }
        return mapVkResult(g_api.vkDeviceWaitIdle(device_), "vulkan.deviceWaitIdle");
    }

    /* V20-007: GPU timestamps. Enabling allocates the query-pool ring lazily; the
     * capability gate is timestampValidBits on the compute queue family. */
    hcsResult setGpuTiming(bool enabled) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!device_) {
            return HCS_E_NOT_INITIALIZED;
        }
        if (!enabled) {
            gpuTiming_ = false;
            return HCS_SUCCESS;
        }
        if (timestampValidBits_ == 0) {
            return fail(HCS_E_UNSUPPORTED_FEATURE, "vulkan.gpuTiming",
                        "compute queue family supports no timestamps");
        }
        if (!g_api.vkCreateQueryPool) {
            return fail(HCS_E_UNSUPPORTED_FEATURE, "vulkan.gpuTiming",
                        "timestamp query functions unavailable");
        }
        for (uint32_t i = 0; i < kTimestampSlots; ++i) {
            if (timestampPools_[i] != VK_NULL_HANDLE) {
                continue;
            }
            VkQueryPoolCreateInfo info{};
            info.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
            info.queryType = VK_QUERY_TYPE_TIMESTAMP;
            info.queryCount = 2;
            const VkResult vk =
                g_api.vkCreateQueryPool(device_, &info, nullptr, &timestampPools_[i]);
            if (vk != VK_SUCCESS) {
                gpuTiming_ = false;
                return mapVkResult(vk, "vulkan.gpuTiming");
            }
        }
        gpuTiming_ = true;
        return HCS_SUCCESS;
    }

    hcsResult lastGpuTime(uint64_t* out_ns) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!device_ || !out_ns) {
            return HCS_E_NOT_INITIALIZED;
        }
        if (!gpuTiming_) {
            return fail(HCS_E_UNSUPPORTED_FEATURE, "vulkan.lastGpuTime",
                        "GPU timing is not enabled");
        }
        VkPhysicalDeviceProperties props{};
        g_api.vkGetPhysicalDeviceProperties(physical_, &props);
        const double period = static_cast<double>(props.limits.timestampPeriod);
        if (period <= 0.0) {
            return fail(HCS_E_UNSUPPORTED_FEATURE, "vulkan.lastGpuTime",
                        "device reports no timestamp period");
        }
        /* The latest slot is (timestampSlot_ - 1) mod N; read it with WAIT_BIT. The
         * caller has already synchronized, so this returns immediately. */
        const uint32_t slot = (timestampSlot_ + kTimestampSlots - 1) % kTimestampSlots;
        VkQueryPool pool = timestampPools_[slot];
        if (pool == VK_NULL_HANDLE) {
            return fail(HCS_E_UNSUPPORTED_FEATURE, "vulkan.lastGpuTime",
                        "no timestamp was recorded");
        }
        uint64_t values[2] = {0, 0};
        const VkResult vk = g_api.vkGetQueryPoolResults(
            device_, pool, 0, 2, sizeof(values), values,
            sizeof(uint64_t), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
        if (vk == VK_NOT_READY) {
            return fail(HCS_E_TIMEOUT, "vulkan.lastGpuTime", "timestamps not ready");
        }
        if (vk != VK_SUCCESS) {
            return mapVkResult(vk, "vulkan.lastGpuTime");
        }
        if (values[1] <= values[0]) {
            return fail(HCS_E_INTERNAL, "vulkan.lastGpuTime", "non-monotone timestamps");
        }
        *out_ns = static_cast<uint64_t>(
            static_cast<double>(values[1] - values[0]) * period);
        return HCS_SUCCESS;
    }

private:
    void destroy()
    {
        if (!device_) {
            return;
        }
        const VkResult idleResult = g_api.vkDeviceWaitIdle(device_);
        const bool lostOnDestroy = (idleResult == VK_ERROR_DEVICE_LOST);
        for (auto& entry : flows_) {
            entry.second->detach();
        }
        flows_.clear();
        for (auto& entry : pipelines_) {
            g_api.vkDestroyPipeline(device_, entry.second, nullptr);
        }
        pipelines_.clear();
        if (descriptorPool_) {
            g_api.vkDestroyDescriptorPool(device_, descriptorPool_, nullptr);
        }
        if (pipelineLayout_) {
            g_api.vkDestroyPipelineLayout(device_, pipelineLayout_, nullptr);
        }
        if (descriptorLayout_) {
            g_api.vkDestroyDescriptorSetLayout(device_, descriptorLayout_, nullptr);
        }
        if (fence_) {
            g_api.vkDestroyFence(device_, fence_, nullptr);
        }
        for (uint32_t i = 0; i < kTimestampSlots; ++i) {
            if (timestampPools_[i] != VK_NULL_HANDLE && g_api.vkDestroyQueryPool) {
                g_api.vkDestroyQueryPool(device_, timestampPools_[i], nullptr);
                timestampPools_[i] = VK_NULL_HANDLE;
            }
        }
        for (uint32_t i = 0; i < kStagingSlots; ++i) {
            StagingSlot& slot = staging_[i];
            if (slot.buffer) {
                g_api.vkDestroyBuffer(device_, slot.buffer, nullptr);
                slot.buffer = VK_NULL_HANDLE;
            }
            if (slot.mapped && slot.memory) {
                g_api.vkUnmapMemory(device_, slot.memory);
                slot.mapped = nullptr;
            }
            if (slot.memory) {
                g_api.vkFreeMemory(device_, slot.memory, nullptr);
                slot.memory = VK_NULL_HANDLE;
            }
            slot.capacity = 0;
        }
        if (commandPool_) {
            g_api.vkDestroyCommandPool(device_, commandPool_, nullptr);
        }
        if (pipelineCache_) {
            const std::string dir = pipelineCacheDir();
            if (!lostOnDestroy && !dir.empty()) {
                size_t bytes = 0;
                if (g_api.vkGetPipelineCacheData(device_, pipelineCache_, &bytes, nullptr) ==
                        VK_SUCCESS &&
                    bytes > 0) {
                    std::vector<unsigned char> data(bytes);
                    if (g_api.vkGetPipelineCacheData(device_, pipelineCache_, &bytes,
                                                     data.data()) == VK_SUCCESS) {
                        savePipelineCache(dir, cacheKey_, data);
                    }
                }
            }
            g_api.vkDestroyPipelineCache(device_, pipelineCache_, nullptr);
            pipelineCache_ = VK_NULL_HANDLE;
        }
        g_api.vkDestroyDevice(device_, nullptr);
        device_ = VK_NULL_HANDLE;
    }

    static uint32_t findMemoryType(const VkPhysicalDeviceMemoryProperties& props,
                                   uint32_t typeBits, VkMemoryPropertyFlags required)
    {
        uint32_t fallback = UINT32_MAX;
        for (uint32_t i = 0; i < props.memoryTypeCount; ++i) {
            if ((typeBits & (1u << i)) == 0) {
                continue;
            }
            const VkMemoryPropertyFlags flags = props.memoryTypes[i].propertyFlags;
            if ((flags & required) == required) {
                if (flags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) {
                    return i;
                }
                if (fallback == UINT32_MAX) {
                    fallback = i;
                }
            }
        }
        return fallback;
    }

    bool createDescriptorLayouts()
    {
        VkDescriptorSetLayoutBinding bindings[kStorageBindingCount]{};
        for (uint32_t i = 0; i < kStorageBindingCount; ++i) {
            bindings[i].binding = i;
            bindings[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            bindings[i].descriptorCount = 1;
            bindings[i].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
        }
        VkDescriptorSetLayoutCreateInfo layoutInfo{};
        layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        layoutInfo.bindingCount = kStorageBindingCount;
        layoutInfo.pBindings = bindings;
        if (g_api.vkCreateDescriptorSetLayout(device_, &layoutInfo, nullptr,
                                              &descriptorLayout_) != VK_SUCCESS) {
            fail(HCS_E_INTERNAL, "vulkan.createDescriptorSetLayout",
                 "descriptor set layout creation failed");
            return false;
        }

        VkPushConstantRange push{};
        push.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
        push.offset = 0;
        push.size = kMaxPushConstants;

        VkPipelineLayoutCreateInfo pipelineInfo{};
        pipelineInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        pipelineInfo.setLayoutCount = 1;
        pipelineInfo.pSetLayouts = &descriptorLayout_;
        pipelineInfo.pushConstantRangeCount = 1;
        pipelineInfo.pPushConstantRanges = &push;
        if (g_api.vkCreatePipelineLayout(device_, &pipelineInfo, nullptr, &pipelineLayout_) !=
            VK_SUCCESS) {
            fail(HCS_E_INTERNAL, "vulkan.createPipelineLayout",
                 "pipeline layout creation failed");
            return false;
        }

        VkDescriptorPoolSize poolSize{};
        poolSize.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        poolSize.descriptorCount = 4096;
        VkDescriptorPoolCreateInfo poolInfo{};
        poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        /* Per-submission descriptor sets are freed individually after their fence completes. */
        poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
        poolInfo.maxSets = 512;
        poolInfo.poolSizeCount = 1;
        poolInfo.pPoolSizes = &poolSize;
        if (g_api.vkCreateDescriptorPool(device_, &poolInfo, nullptr, &descriptorPool_) !=
            VK_SUCCESS) {
            fail(HCS_E_INTERNAL, "vulkan.createDescriptorPool",
                 "descriptor pool creation failed");
            return false;
        }
        return true;
    }

    hcsResult createProgram(hcs_program_t* program, const void* data, size_t byteSize) override
    {
        if (!program || !data || byteSize == 0) {
            return fail(HCS_E_INVALID_ARGUMENT, "vulkan.createProgram",
                        "program, data and size must be valid");
        }
        const unsigned char* bytes = static_cast<const unsigned char*>(data);
        program->spirv.assign(bytes, bytes + byteSize);
        return HCS_SUCCESS;
    }

    hcsResult createProgramKernel(hcs_program_t* program, hcs_kernel_t*) override
    {
        if (!program || program->spirv.empty()) {
            return fail(HCS_E_INVALID_ARGUMENT, "vulkan.createProgramKernel",
                        "program has no SPIR-V module");
        }
        return HCS_SUCCESS;
    }

    hcsResult pipelineFor(hcs_kernel_t* kernel, VkPipeline* out)
    {
        const uint64_t key = kernel->def ? (0x10000ull + static_cast<uint64_t>(kernel->def->id))
                                         : kernel->uid;
        auto it = pipelines_.find(key);
        if (it != pipelines_.end()) {
            *out = it->second;
            return HCS_SUCCESS;
        }
        const unsigned char* bytes = nullptr;
        size_t byteCount = 0;
        SpvBlob blob{nullptr, 0};
        if (kernel->def) {
            blob = blobFor(kernel->def->id);
            bytes = blob.data;
            byteCount = blob.size;
        } else if (kernel->program) {
            bytes = kernel->program->spirv.data();
            byteCount = kernel->program->spirv.size();
        }
        if (!bytes || byteCount == 0) {
            return fail(HCS_E_KERNEL_NOT_FOUND, "vulkan.pipeline",
                        "no SPIR-V module for this kernel");
        }
        VkShaderModuleCreateInfo moduleInfo{};
        moduleInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        moduleInfo.codeSize = byteCount;
        moduleInfo.pCode = reinterpret_cast<const uint32_t*>(bytes);
        VkShaderModule module = VK_NULL_HANDLE;
        VkResult vk =
            g_api.vkCreateShaderModule(device_, &moduleInfo, nullptr, &module);
        if (vk != VK_SUCCESS) {
            return mapVkResult(vk, "vulkan.createShaderModule");
        }

        VkComputePipelineCreateInfo pipelineInfo{};
        pipelineInfo.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
        pipelineInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        pipelineInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        pipelineInfo.stage.module = module;
        pipelineInfo.stage.pName = "main";
        pipelineInfo.layout = pipelineLayout_;
        VkPipeline pipeline = VK_NULL_HANDLE;
        vk = g_api.vkCreateComputePipelines(device_, pipelineCache_, 1, &pipelineInfo,
                                            nullptr, &pipeline);
        g_api.vkDestroyShaderModule(device_, module, nullptr);
        if (vk != VK_SUCCESS) {
            return mapVkResult(vk, "vulkan.createComputePipeline");
        }
        pipelines_[key] = pipeline;
        *out = pipeline;
        return HCS_SUCCESS;
    }

    hcs_device_t* deviceRecord_ = nullptr;
    VkPhysicalDevice physical_ = VK_NULL_HANDLE;
    VkDevice device_ = VK_NULL_HANDLE;
    VkQueue queue_ = VK_NULL_HANDLE;
    uint32_t queueFamily_ = 0;
    uint32_t maxWorkgroupCount_[3]{};
    bool timelineCapable_ = false;
    uint32_t timestampValidBits_ = 0;
    bool preferDeviceLocal_ = false;
    static constexpr uint32_t kStagingSlots = 4;
    StagingSlot staging_[kStagingSlots]{};
    uint32_t stagingSlot_ = 0;
    static constexpr uint32_t kTimestampSlots = 8;
    VkQueryPool timestampPools_[kTimestampSlots]{};
    uint32_t timestampSlot_ = 0;
    bool gpuTiming_ = false;
    volatile uint64_t lastGpuNs_ = 0;
    VkCommandPool commandPool_ = VK_NULL_HANDLE;
    VkCommandBuffer commandBuffer_ = VK_NULL_HANDLE;
    VkFence fence_ = VK_NULL_HANDLE;
    VkDescriptorSetLayout descriptorLayout_ = VK_NULL_HANDLE;
    VkPipelineLayout pipelineLayout_ = VK_NULL_HANDLE;
    VkDescriptorPool descriptorPool_ = VK_NULL_HANDLE;
    VkPipelineCache pipelineCache_ = VK_NULL_HANDLE;
    std::string cacheKey_;
    std::unordered_map<uint64_t, VkPipeline> pipelines_;
    std::vector<std::pair<hcs_flow_t*, VulkanFlow*>> flows_;
    std::mutex mutex_;
    uint64_t memoryCap_ = 0;
    uint64_t allocated_ = 0;
};

} // namespace

void enumerateVulkanDevices(std::vector<std::unique_ptr<hcs_device_t>>& out)
{
    if (!initVulkanGlobal()) {
        std::fprintf(stderr,
                     "[hcs] Vulkan loader not usable; CPU backend remains available\n");
        return;
    }
    uint32_t count = 0;
    if (g_api.vkEnumeratePhysicalDevices(g_instance, &count, nullptr) != VK_SUCCESS ||
        count == 0) {
        return;
    }
    std::vector<VkPhysicalDevice> physical(count);
    if (g_api.vkEnumeratePhysicalDevices(g_instance, &count, physical.data()) !=
        VK_SUCCESS) {
        return;
    }
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t family = 0;
        if (!hasComputeQueue(physical[i], &family)) {
            continue;
        }
        auto device = std::make_unique<hcs_device_t>();
        populateDeviceRecord(device.get(), physical[i], i);
        out.push_back(std::move(device));
    }
}

void shutdownVulkanGlobal()
{
    if (g_initialized && g_instance != VK_NULL_HANDLE) {
        g_api.vkDestroyInstance(g_instance, nullptr);
        g_instance = VK_NULL_HANDLE;
        g_initialized = false;
    }
    /* The DLL handle is intentionally kept for the process lifetime. */
}

hcsResult hcsVulkanQueryBudget(hcs_device_t* device, hcsMemoryBudget* io)
{
    if (!device || !device->native || !g_initialized) {
        return HCS_E_NOT_INITIALIZED;
    }
    auto physical = reinterpret_cast<VkPhysicalDevice>(device->native);
    VkPhysicalDeviceMemoryProperties props{};
    VkPhysicalDeviceMemoryBudgetPropertiesEXT budget{};
    bool hasBudget = false;
    if (!queryMemoryBudget(physical, &props, &budget, &hasBudget)) {
        return HCS_E_UNSUPPORTED_FEATURE;
    }
    uint64_t usage = 0;
    io->heap_bytes = heapTotals(props, &budget, hasBudget, &usage);
    io->usage_bytes = usage;
    if (hasBudget) {
        uint64_t budgetSum = 0;
        for (uint32_t i = 0; i < props.memoryHeapCount; ++i) {
            if (props.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) {
                budgetSum += budget.heapBudget[i];
            }
        }
        io->budget_bytes = budgetSum;
        io->available_bytes = budgetSum > usage ? budgetSum - usage : 0;
    } else {
        io->budget_bytes = io->heap_bytes;
        io->available_bytes =
            io->heap_bytes > usage ? io->heap_bytes - usage : 0;
    }
    return HCS_SUCCESS;
}

std::unique_ptr<BackendContext> createVulkanContext(hcs_device_t* device, uint64_t memoryCap)
{
    auto context = std::make_unique<VulkanContext>(device, memoryCap);
    if (!context->init()) {
        return nullptr;
    }
    return context;
}

} // namespace hcs

#else /* HCS_ENABLE_VULKAN */

namespace hcs {

void enumerateVulkanDevices(std::vector<std::unique_ptr<hcs_device_t>>& out)
{
    (void)out;
}

void shutdownVulkanGlobal() {}

hcsResult hcsVulkanQueryBudget(hcs_device_t* device, hcsMemoryBudget* io)
{
    (void)device;
    (void)io;
    return HCS_E_UNSUPPORTED_FEATURE;
}

std::unique_ptr<BackendContext> createVulkanContext(hcs_device_t* device, uint64_t memoryCap)
{
    (void)device;
    (void)memoryCap;
    fail(HCS_E_UNSUPPORTED_FEATURE, "createVulkanContext",
         "this build was configured without the Vulkan backend");
    return nullptr;
}

} // namespace hcs

#endif
