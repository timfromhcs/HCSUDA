/* V21-004: hardware profile + fit classification contract tests.
 * The classify function is pure over (profile, file_bytes, kv_estimate), so all
 * six fit classes are covered synthetically without touching the real hardware.
 * The probe itself is verified only for structural honesty: fields measured,
 * UNKNOWN never maps to a positive class. */

#include "test_framework.h"
#include "test_helpers.h"
#include "inference/runtime/hardware_profile.h"

#include <cstring>
#include <string>

using hcs::inference::classifyGgufFit;
using hcs::inference::FitClass;
using hcs::inference::FitResult;
using hcs::inference::HardwareProfile;
using hcs::inference::probeHardwareProfile;

namespace {

HardwareProfile umaProfile(uint64_t ramGiB)
{
    HardwareProfile p;
    const uint64_t gib = 1024ull * 1024ull * 1024ull;
    p.backend = "Vulkan";
    p.device_name = "test-uma";
    p.uma = true;
    p.ram_total_bytes = ramGiB * gib;
    p.ram_available_bytes = ramGiB * gib;
    p.heap_bytes = ramGiB * gib; /* UMA: heap == RAM */
    p.budget_bytes = ramGiB * gib;
    /* Mirror the real planning fraction (0.55 of heap) so the classes sit where
       the live system will place them. */
    p.usable_bytes = static_cast<uint64_t>(static_cast<double>(p.heap_bytes) * 0.55);
    return p;
}

HardwareProfile discreteProfile(uint64_t vramGiB, uint64_t ramGiB)
{
    HardwareProfile p;
    const uint64_t gib = 1024ull * 1024ull * 1024ull;
    p.backend = "Vulkan";
    p.device_name = "test-discrete";
    p.uma = false;
    p.ram_total_bytes = ramGiB * gib;
    p.ram_available_bytes = ramGiB * gib;
    p.heap_bytes = vramGiB * gib;
    p.budget_bytes = vramGiB * gib;
    p.usable_bytes = static_cast<uint64_t>(static_cast<double>(p.heap_bytes) * 0.90);
    return p;
}

} // namespace

HCS_TEST(hardware_profile_fit_classes_are_complete)
{
    const uint64_t gib = 1024ull * 1024ull * 1024ull;

    /* 16 GiB UMA (reference 680M class): usable = 0.55 * 16 = 8.8 GiB. */
    const HardwareProfile uma = umaProfile(16);

    /* FULL_GPU: 6 GiB weights, small KV -> far under the 8.8 GiB budget. */
    {
        const FitResult r = classifyGgufFit(uma, 6 * gib, 512ull * 1024ull * 1024ull);
        CHECK_EQ(std::string(r.fit_name), std::string("FULL_GPU"));
    }
    /* MARGINAL: 8.2 GiB total -> inside budget but within the 1 GiB headroom. */
    {
        const FitResult r = classifyGgufFit(uma, 7 * gib, 600ull * 1024ull * 1024ull);
        CHECK_EQ(std::string(r.fit_name), std::string("MARGINAL"));
    }
    /* RAM: above the UMA planning budget but inside total RAM. */
    {
        const FitResult r = classifyGgufFit(uma, 12 * gib, 1024ull * 1024ull * 1024ull);
        CHECK_EQ(std::string(r.fit_name), std::string("RAM"));
    }
    /* OOM: beyond total RAM. */
    {
        const FitResult r = classifyGgufFit(uma, 20 * gib, 2 * gib);
        CHECK_EQ(std::string(r.fit_name), std::string("OOM"));
    }

    /* 8 GiB discrete + 32 GiB RAM: usable = 7.2 GiB. PARTIAL sits between. */
    const HardwareProfile discrete = discreteProfile(8, 32);
    {
        const FitResult r = classifyGgufFit(discrete, 10 * gib, 1024ull * 1024ull * 1024ull);
        CHECK_EQ(std::string(r.fit_name), std::string("PARTIAL"));
    }
    {
        const FitResult r = classifyGgufFit(discrete, 4 * gib, 256ull * 1024ull * 1024ull);
        CHECK_EQ(std::string(r.fit_name), std::string("FULL_GPU"));
    }

    /* UNKNOWN: incomplete profile. UNKNOWN is never a positive class. */
    {
        HardwareProfile empty;
        empty.backend = "Vulkan";
        const FitResult r = classifyGgufFit(empty, 4 * gib, 0);
        CHECK_EQ(std::string(r.fit_name), std::string("UNKNOWN"));
        CHECK(r.fit == FitClass::Unknown);
    }
    {
        HardwareProfile noBackend;
        noBackend.backend = "";
        noBackend.usable_bytes = 8 * gib;
        noBackend.ram_total_bytes = 16 * gib;
        const FitResult r = classifyGgufFit(noBackend, 4 * gib, 0);
        CHECK_EQ(std::string(r.fit_name), std::string("UNKNOWN"));
    }

    /* Overflow guard: absurd sizes cannot wrap into a positive class. */
    {
        const FitResult r = classifyGgufFit(uma, (1ULL << 44), (1ULL << 44));
        CHECK_EQ(std::string(r.fit_name), std::string("OOM"));
    }
}

HCS_TEST(hardware_profile_probe_reports_measured_fields)
{
    const HardwareProfile p = probeHardwareProfile();
    /* RAM total is measured: zero is only plausible on exotic systems, so we
       require the field to be populated on this machine (reference: 16 GiB). */
    CHECK(p.ram_total_bytes > 0);
    CHECK(p.ram_available_bytes <= p.ram_total_bytes);
    /* A usable budget exists and never exceeds the total heap or RAM. */
    CHECK(p.usable_bytes > 0);
    if (p.heap_bytes > 0) {
        CHECK(p.usable_bytes <= p.heap_bytes);
    }
    CHECK(p.usable_bytes <= p.ram_total_bytes);
    /* Backend string is one of the documented states. */
    CHECK(p.backend == "Vulkan" || p.backend == "CPU");
    /* JSON round-trip contains the honest planning note. */
    const std::string json = hcs::inference::hardwareProfileToJson(p);
    CHECK_MSG(json.find("\"planning_note\"") != std::string::npos, json.c_str());
    CHECK_MSG(json.find("\"uma\":") != std::string::npos, json.c_str());
}
