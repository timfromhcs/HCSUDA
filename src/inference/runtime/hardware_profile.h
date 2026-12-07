#pragma once

#include "hcsuda/hcsuda.h"

#include <cstdint>
#include <string>

namespace hcs::inference {

/* V21-004: hardware profile for model-fit classification.
 *
 * Every field is measured (GlobalMemoryStatusEx / Vulkan memory budget via
 * hcsGetMemoryBudget) — nothing is hardcoded. `usable_bytes` is the honest
 * planning budget: on UMA devices the driver-reported heap is shared with the
 * OS, so a conservative fraction is applied; on CPU-only runs a fraction of
 * physical RAM. The fractions follow published local-LLM tooling practice
 * (gguf-autopilot: ~65-75% of RAM; UMA reserves system overhead) and exist to
 * keep the machine out of uncontrolled swap (V9 contract §8.2). */

struct HardwareProfile {
    /* System RAM (Windows: GlobalMemoryStatusEx ullTotalPhys / ullAvailPhys). */
    uint64_t ram_total_bytes = 0;
    uint64_t ram_available_bytes = 0;

    /* Best compute device as reported by the runtime backend probe. */
    std::string backend;       /* "Vulkan" or "CPU" */
    std::string device_name;
    bool uma = false;          /* unified memory: heap covers both CPU and GPU */
    uint64_t heap_bytes = 0;   /* driver-reported device heap */
    uint64_t budget_bytes = 0; /* driver-reported remaining budget */
    uint64_t usage_bytes = 0;  /* driver-reported current usage */

    /* Derived planning budget for weights+KV+overhead (never shown as "free VRAM"). */
    uint64_t usable_bytes = 0;
};

/* Fit classification for one candidate GGUF file.
 * UNKNOWN is never mapped to a positive class (V21-FIT-G1). */
enum class FitClass {
    FullGpu,   /* weights+KV+overhead fit inside usable budget with headroom */
    Marginal,  /* fits but within the last ~1 GiB of headroom (load can fail) */
    Partial,   /* exceeds usable budget but fits in RAM total (offload needed) */
    Ram,       /* no usable compute budget; RAM fallback only (slower) */
    Oom,       /* exceeds combined compute budget and RAM */
    Unknown,   /* not enough data to classify */
};

struct FitResult {
    FitClass fit = FitClass::Unknown;
    const char* fit_name = "UNKNOWN";
    uint64_t weights_bytes = 0;
    uint64_t kv_cache_bytes = 0;
    uint64_t overhead_bytes = 0;
    uint64_t total_bytes = 0;
    std::string reason;
};

HardwareProfile probeHardwareProfile();
FitResult classifyGgufFit(const HardwareProfile& profile,
                          uint64_t file_bytes,
                          uint64_t kv_cache_bytes_estimate);

std::string hardwareProfileToJson(const HardwareProfile& p);
std::string fitResultToJson(const FitResult& f, const HardwareProfile& p);

} // namespace hcs::inference
