#include "test_framework.h"
#include "test_helpers.h"

#include <string>
#include <vector>

namespace {

const char* kAdvertisedKernels[] = {
    "vecadd_f32", "vecsub_f32", "vecmul_f32", "vecdiv_f32", "fill_f32", "copy_f32",
    "scale_f32", "reduce_sum_f32", "reduce_final_f32", "reduce_max_f32",
    "reduce_max_final_f32", "reduce_min_f32", "reduce_min_final_f32", "clamp_f32",
    "scan_f32", "scan_add_offsets_f32", "transpose_f32", "matmul_f32", "matadd_f32",
    "matsub_f32", "matscale_f32", "matvec_f32", "gemm_f32", "dot_f32", "histogram_u32"
};

} // namespace

HCS_TEST(kernel_registry_matches_documented_names)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_CPU)) {
        hcstest::reportSkip("no CPU device available");
        return;
    }
    for (const char* name : kAdvertisedKernels) {
        hcsKernel kernel = nullptr;
        const hcsResult result = hcsKernelCreate(session.context, name, &kernel);
        CHECK_MSG(result == HCS_SUCCESS, std::string("advertised kernel missing: ") + name);
        if (result == HCS_SUCCESS) {
            hcsKernelDestroy(kernel);
        }
    }
    static_assert(std::size(kAdvertisedKernels) == 25u, "expected 25 advertised kernels");
}
