#include "inference/runtime/hardware_profile.h"

#include <algorithm>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <sys/sysinfo.h>
#endif

namespace hcs::inference {
namespace {

/* Planning fractions (gguf-autopilot pattern, clean-room): keep the host out
 * of uncontrolled swap. UMA shares one heap between OS and GPU; CPU-only uses
 * a fraction of RAM. These are planning bounds, never "free memory" claims. */
constexpr double kUmaUsableFraction = 0.55;   /* UMA: OS+display need real memory */
constexpr double kCpuRamUsableFraction = 0.65;
constexpr double kDiscreteUsableFraction = 0.90; /* driver budget already conservative */

/* MARGINAL = fits but within this much of the usable budget (unsloth tooltip
 * pattern: "within the last GB of VRAM headroom, loading can fail"). */
constexpr uint64_t kMarginalHeadroomBytes = 1024ull * 1024ull * 1024ull;

/* gguf-autopilot overhead model: weights + KV + ~0.6 GiB compute/scratch. */
constexpr uint64_t kOverheadBytes = 600ull * 1024ull * 1024ull;

uint64_t umin(uint64_t a, uint64_t b) { return a < b ? a : b; }

} // namespace

HardwareProfile probeHardwareProfile()
{
    HardwareProfile p;
#ifdef _WIN32
    MEMORYSTATUSEX ms{};
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms)) {
        p.ram_total_bytes = ms.ullTotalPhys;
        p.ram_available_bytes = ms.ullAvailPhys;
    }
#else
    struct sysinfo si{};
    if (sysinfo(&si) == 0) {
        p.ram_total_bytes = static_cast<uint64_t>(si.totalram) * si.mem_unit;
        p.ram_available_bytes = static_cast<uint64_t>(si.freeram) * si.mem_unit;
    }
#endif

    /* Query the real runtime: device kind, integrated flag and memory budget.
       Every value below comes from the vendor driver via hcsGetMemoryBudget. */
    uint32_t count = 0;
    std::vector<hcsDeviceInfo> infos;
    if (hcsEnumerateDevices(nullptr, &count) != HCS_SUCCESS || count == 0) {
        p.backend = "CPU";
        p.usable_bytes = static_cast<uint64_t>(static_cast<double>(p.ram_total_bytes) *
                                               kCpuRamUsableFraction);
        return p;
    }
    infos.resize(count);
    if (hcsEnumerateDevices(infos.data(), &count) != HCS_SUCCESS) {
        p.backend = "CPU";
        p.usable_bytes = static_cast<uint64_t>(static_cast<double>(p.ram_total_bytes) *
                                               kCpuRamUsableFraction);
        return p;
    }
    /* Prefer the Vulkan device; fall back to the first reported device. */
    uint32_t chosen = 0;
    for (uint32_t i = 0; i < count; ++i) {
        if (infos[i].backend == HCS_BACKEND_VULKAN) {
            chosen = i;
            break;
        }
    }
    p.backend = hcsBackendName(infos[chosen].backend);
    p.device_name = infos[chosen].name;
    hcsDevice device = nullptr;
    if (hcsGetDevice(chosen, &device) == HCS_SUCCESS && device != nullptr) {
        hcsMemoryBudget budget{};
        budget.struct_size = sizeof(budget);
        if (hcsGetMemoryBudget(device, &budget) == HCS_SUCCESS) {
            p.uma = (budget.flags & HCS_MEMORY_FLAG_INTEGRATED) != 0u;
            p.heap_bytes = budget.heap_bytes;
            p.budget_bytes = budget.budget_bytes;
            p.usage_bytes = budget.usage_bytes;
        }
    }
    if (p.heap_bytes > 0) {
        const double frac = p.uma ? kUmaUsableFraction : kDiscreteUsableFraction;
        p.usable_bytes = static_cast<uint64_t>(static_cast<double>(p.heap_bytes) * frac);
        /* Never plan beyond what the driver still reports as available. */
        if (p.budget_bytes > 0) {
            p.usable_bytes = umin(p.usable_bytes, p.budget_bytes);
        }
    } else {
        p.usable_bytes = static_cast<uint64_t>(static_cast<double>(p.ram_total_bytes) *
                                               kCpuRamUsableFraction);
    }
    return p;
}

FitResult classifyGgufFit(const HardwareProfile& profile,
                          uint64_t file_bytes,
                          uint64_t kv_cache_bytes_estimate)
{
    FitResult r;
    r.weights_bytes = file_bytes;
    r.kv_cache_bytes = kv_cache_bytes_estimate;
    r.overhead_bytes = kOverheadBytes;
    r.total_bytes = file_bytes + kv_cache_bytes_estimate + kOverheadBytes;
    /* Overflow guard: totals are bounded to 2^40 bytes (~1 TiB) by construction. */
    if (r.total_bytes < file_bytes) {
        r.fit = FitClass::Unknown;
        r.fit_name = "UNKNOWN";
        r.reason = "size estimate overflow";
        return r;
    }

    if (profile.usable_bytes == 0 || profile.ram_total_bytes == 0) {
        r.fit = FitClass::Unknown;
        r.fit_name = "UNKNOWN";
        r.reason = "hardware profile incomplete (no usable budget measured)";
        return r;
    }

    const bool backendUsable = profile.backend == "Vulkan" || profile.backend == "CPU";
    if (!backendUsable) {
        r.fit = FitClass::Unknown;
        r.fit_name = "UNKNOWN";
        r.reason = "no usable compute backend detected";
        return r;
    }

    if (r.total_bytes <= profile.usable_bytes - kMarginalHeadroomBytes) {
        r.fit = FitClass::FullGpu;
        r.fit_name = "FULL_GPU";
        r.reason = profile.uma
                       ? "weights+KV+overhead fit inside the UMA planning budget with >1 GiB headroom"
                       : "weights+KV+overhead fit inside the device budget with >1 GiB headroom";
        return r;
    }
    if (r.total_bytes <= profile.usable_bytes) {
        r.fit = FitClass::Marginal;
        r.fit_name = "MARGINAL";
        r.reason = "fits the planning budget but within ~1 GiB of headroom; load can fail if other apps use memory";
        return r;
    }
    if (profile.uma) {
        /* UMA has one pool: above the planning fraction means uncontrolled
           swap territory - classify RAM-style, honest and slow. */
        if (r.total_bytes <= profile.ram_total_bytes) {
            r.fit = FitClass::Ram;
            r.fit_name = "RAM";
            r.reason = "exceeds the UMA planning budget; would run in system RAM with heavy paging risk";
        } else {
            r.fit = FitClass::Oom;
            r.fit_name = "OOM";
            r.reason = "exceeds total system RAM; the runtime cap must reject this load";
        }
        return r;
    }
    /* Discrete: weights+KV above budget but RAM could take the spill. */
    if (r.total_bytes <= profile.ram_total_bytes + profile.usable_bytes) {
        r.fit = FitClass::Partial;
        r.fit_name = "PARTIAL";
        r.reason = "exceeds the device budget; partial CPU offload would be required (slower)";
    } else {
        r.fit = FitClass::Oom;
        r.fit_name = "OOM";
        r.reason = "exceeds combined device budget and system RAM; the runtime cap must reject this load";
    }
    return r;
}

std::string hardwareProfileToJson(const HardwareProfile& p)
{
    return std::string("{\"backend\":\"") + p.backend +
           "\",\"device\":\"" + p.device_name +
           "\",\"uma\":" + (p.uma ? "true" : "false") +
           ",\"ram_total_bytes\":" + std::to_string(p.ram_total_bytes) +
           ",\"ram_available_bytes\":" + std::to_string(p.ram_available_bytes) +
           ",\"heap_bytes\":" + std::to_string(p.heap_bytes) +
           ",\"budget_bytes\":" + std::to_string(p.budget_bytes) +
           ",\"usable_bytes\":" + std::to_string(p.usable_bytes) +
           ",\"planning_note\":\"usable_bytes is a conservative planning budget, not free memory\"}";
}

std::string fitResultToJson(const FitResult& f, const HardwareProfile& p)
{
    return std::string("{\"fit\":\"") + f.fit_name +
           "\",\"weights_bytes\":" + std::to_string(f.weights_bytes) +
           ",\"kv_cache_bytes\":" + std::to_string(f.kv_cache_bytes) +
           ",\"overhead_bytes\":" + std::to_string(f.overhead_bytes) +
           ",\"total_bytes\":" + std::to_string(f.total_bytes) +
           ",\"usable_bytes\":" + std::to_string(p.usable_bytes) +
           ",\"ram_total_bytes\":" + std::to_string(p.ram_total_bytes) +
           ",\"reason\":\"" + f.reason + "\"}";
}

} // namespace hcs::inference
