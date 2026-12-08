#include "test_framework.h"
#include "test_helpers.h"

#include <cctype>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace {

const char* kAdvertisedKernels[] = {
    "vecadd_f32", "vecsub_f32", "vecmul_f32", "vecdiv_f32", "fill_f32", "copy_f32",
    "scale_f32", "reduce_sum_f32", "reduce_final_f32", "reduce_max_f32",
    "reduce_max_final_f32", "reduce_min_f32", "reduce_min_final_f32", "clamp_f32",
    "scan_f32", "scan_add_offsets_f32", "transpose_f32", "matmul_f32", "matadd_f32",
    "matsub_f32", "matscale_f32", "matvec_f32", "gemm_f32", "dot_f32", "histogram_u32",
    "plasma_rgba_u32", "dequant_q8_0_f32", "dequant_f16_f32", "gemv_q8_0_f32", "gemv_f16_f32", "gemv_q8_0_split_f32", "gemv_f16_split_f32", "dequant_q4_0_f32", "gemv_q4_0_split_f32", "dequant_q6_k_f32"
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
    static_assert(std::size(kAdvertisedKernels) == 35u, "expected 35 advertised kernels");
}

struct ExpectedManifest {
    const char* id;
    uint32_t local_size;
    const char* dtype;
    const char* cpu_test_id;
    const char* vulkan_test_id;
};

const ExpectedManifest kExpectedManifests[] = {
    {"vecadd_f32", 64u, "f32", "vecadd_f32_cpu_reference", "vecadd_f32_vulkan_reference"},
    {"vecsub_f32", 64u, "f32", "binary_vec_kernels_match_reference", "binary_vec_kernels_match_reference"},
    {"vecmul_f32", 64u, "f32", "binary_vec_kernels_match_reference", "binary_vec_kernels_match_reference"},
    {"vecdiv_f32", 64u, "f32", "binary_vec_kernels_match_reference", "binary_vec_kernels_match_reference"},
    {"fill_f32", 64u, "f32", "fill_and_copy_match_reference", "fill_and_copy_match_reference"},
    {"copy_f32", 64u, "f32", "fill_and_copy_match_reference", "fill_and_copy_match_reference"},
    {"scale_f32", 64u, "f32", "cpu_scale_matches_reference", "scale_edge_cases_match_reference"},
    {"reduce_sum_f32", 256u, "f32", "cpu_reduce_matches_reference", "vulkan_reduce_matches_cpu_reference"},
    {"reduce_final_f32", 256u, "f32", "reduce_final_cpu_matches_reference", "reduce_final_vulkan_matches_reference"},
    {"reduce_max_f32", 256u, "f32", "reduce_max_matches_reference", "reduce_max_matches_reference"},
    {"reduce_max_final_f32", 256u, "f32", "reduce_max_matches_reference", "reduce_max_matches_reference"},
    {"reduce_min_f32", 256u, "f32", "reduce_min_matches_reference", "reduce_min_matches_reference"},
    {"reduce_min_final_f32", 256u, "f32", "reduce_min_matches_reference", "reduce_min_matches_reference"},
    {"clamp_f32", 64u, "f32", "clamp_matches_reference", "clamp_matches_reference"},
    {"scan_f32", 256u, "f32", "scan_cpu_odd_size_matches_reference", "scan_vulkan_odd_size_matches_reference"},
    {"scan_add_offsets_f32", 256u, "f32", "global_scan_cpu_matches_reference", "global_scan_vulkan_matches_reference"},
    {"transpose_f32", 16u, "f32", "transpose_cpu_odd_dimensions", "transpose_vulkan_odd_dimensions"},
    {"matmul_f32", 16u, "f32", "cpu_matmul_matches_reference", "vulkan_matmul_matches_cpu_reference"},
    {"matadd_f32", 16u, "f32", "matadd_cpu_matches_reference", "matadd_vulkan_matches_reference"},
    {"matsub_f32", 16u, "f32", "matrix_sub_and_scale_match_reference", "matrix_sub_and_scale_match_reference"},
    {"matscale_f32", 16u, "f32", "matrix_sub_and_scale_match_reference", "matrix_sub_and_scale_match_reference"},
    {"matvec_f32", 64u, "f32", "matvec_matches_reference", "matvec_matches_reference"},
    {"gemm_f32", 16u, "f32", "gemm_matches_reference", "gemm_matches_reference"},
    {"dot_f32", 256u, "f32", "dot_matches_reference", "dot_matches_reference"},
    {"histogram_u32", 256u, "u32", "histogram_cpu_matches_reference", "histogram_vulkan_matches_reference"},
    {"plasma_rgba_u32", 16u, "u32", "plasma_rgba_matches_reference", "plasma_rgba_matches_reference"},
{"dequant_q8_0_f32", 64u, "f32", "dequant_q8_0_matches_cpu_oracle", "dequant_q8_0_matches_cpu_oracle"},
{"dequant_f16_f32", 64u, "f32", "dequant_f16_matches_cpu_oracle", "dequant_f16_matches_cpu_oracle"},
{"gemv_q8_0_f32", 64u, "f32", "gemv_q8_0_matches_cpu_oracle", "gemv_q8_0_matches_cpu_oracle"},
{"gemv_f16_f32", 64u, "f32", "gemv_f16_matches_cpu_oracle", "gemv_f16_matches_cpu_oracle"},
{"gemv_q8_0_split_f32", 64u, "f32", "gemv_q8_0_split_matches_cpu_oracle", "gemv_q8_0_split_matches_cpu_oracle"},
{"gemv_f16_split_f32", 64u, "f32", "gemv_f16_split_matches_cpu_oracle", "gemv_f16_split_matches_cpu_oracle"},
{"dequant_q4_0_f32", 64u, "f32", "dequant_q4_0_matches_cpu_oracle", "dequant_q4_0_matches_cpu_oracle"},
{"gemv_q4_0_split_f32", 64u, "f32", "gemv_q4_0_split_matches_cpu_oracle", "gemv_q4_0_split_matches_cpu_oracle"},
{"dequant_q6_k_f32", 64u, "f32", "dequant_q6_k_matches_cpu_oracle", "dequant_q6_k_matches_cpu_oracle"},
};

HCS_TEST(kernel_manifests_match_registry)
{
    uint32_t count = 0;
    HCS_REQUIRE_OK(hcsEnumerateKernels(nullptr, &count));
    std::vector<hcsKernelInfo> info(count);
    for (auto& item : info) item.struct_size = sizeof(item);
    HCS_REQUIRE_OK(hcsEnumerateKernels(info.data(), &count));

    for (const auto& expected : kExpectedManifests) {
        const std::string path = std::string(HCS_TEST_SOURCE_DIR) +
                                 "/tests/fixtures/kernels/" + expected.id + ".manifest.json";
        std::ifstream stream(path, std::ios::binary);
        CHECK_MSG(stream.good(), path);
        if (!stream.good()) continue;
        const std::string raw((std::istreambuf_iterator<char>(stream)),
                              std::istreambuf_iterator<char>());
        CHECK(raw.size() > 32u && raw.size() <= 64u * 1024u);
        std::string compact;
        for (const char ch : raw) {
            if (!std::isspace(static_cast<unsigned char>(ch))) compact += ch;
        }
        const auto require = [&](const std::string& token) {
            CHECK_MSG(compact.find(token) != std::string::npos,
                      std::string(expected.id) + " manifest missing: " + token);
        };
        require("\"schema_version\":1");
        require(std::string("\"id\":\"") + expected.id + "\"");
        require("\"status\":\"stable\"");
        require(std::string("\"dtype\":\"") + expected.dtype + "\"");
        require(std::string("\"local_size_x\":") + std::to_string(expected.local_size));
        require("\"backend\":\"vulkan\"");
        require("\"backend\":\"cpu\"");
        require(std::string("\"test_id\":\"") + expected.cpu_test_id + "\"");
        require(std::string("\"test_id\":\"") + expected.vulkan_test_id + "\"");

        bool found = false;
        for (const auto& item : info) {
            if (std::string(item.name) == expected.id) {
                found = true;
                CHECK_EQ(item.local_size_x, expected.local_size);
            }
        }
        CHECK_MSG(found, std::string("registry missing: ") + expected.id);
    }
    static_assert(std::size(kExpectedManifests) == 35u, "expected 35 manifested kernels");
}
