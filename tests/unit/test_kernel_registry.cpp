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

struct ExpectedManifest {
    const char* id;
    uint32_t local_size;
    const char* test_id;
};

const ExpectedManifest kExpectedManifests[] = {
    {"vecadd_f32", 64u, "vecadd_f32_cpu_reference"},
    {"reduce_sum_f32", 256u, "cpu_reduce_matches_reference"},
    {"matmul_f32", 16u, "cpu_matmul_matches_reference"},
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
        require("\"dtype\":\"f32\"");
        require(std::string("\"local_size_x\":") + std::to_string(expected.local_size));
        require("\"backend\":\"vulkan\"");
        require("\"backend\":\"cpu\"");
        require(std::string("\"test_id\":\"") + expected.test_id + "\"");

        bool found = false;
        for (const auto& item : info) {
            if (std::string(item.name) == expected.id) {
                found = true;
                CHECK_EQ(item.local_size_x, expected.local_size);
            }
        }
        CHECK_MSG(found, std::string("registry missing: ") + expected.id);
    }
    static_assert(std::size(kExpectedManifests) == 3u, "expected three manifested kernels");
}
