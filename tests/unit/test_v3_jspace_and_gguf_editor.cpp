#include "test_framework.h"

#include "inference/gguf_adapter/gguf_adapter.h"
#include "inference/gguf_editor/gguf_editor.h"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <vector>

namespace {

void writeU32(std::ofstream& os, uint32_t v) { os.write(reinterpret_cast<const char*>(&v), 4); }
void writeU64(std::ofstream& os, uint64_t v) { os.write(reinterpret_cast<const char*>(&v), 8); }
void writeStr(std::ofstream& os, const std::string& s)
{
    writeU64(os, s.size());
    os.write(s.data(), static_cast<std::streamsize>(s.size()));
}

} // namespace

HCS_TEST(v3_gguf_editor_inspects_and_edits_f32_tensor_safely)
{
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto tmp = std::filesystem::temp_directory_path() /
                     ("hcsuda-v3-edit-" + std::to_string(stamp) + ".gguf");

    {
        std::ofstream os(tmp, std::ios::binary);
        CHECK(os.is_open());
        writeU32(os, 0x46554747u); /* GGUF */
        writeU32(os, 3u);          /* v3 */
        writeU64(os, 1u);          /* 1 tensor */
        writeU64(os, 0u);          /* 0 kv */

        writeStr(os, "blk.0.attn_norm.weight");
        writeU32(os, 1u);          /* 1D */
        writeU64(os, 8u);          /* 8 floats */
        writeU32(os, 0u);          /* F32 */
        writeU64(os, 0u);          /* offset 0 */

        const auto pos = static_cast<uint64_t>(os.tellp());
        const uint64_t aligned = (pos + 31u) & ~uint64_t{31};
        for (uint64_t p = pos; p < aligned; ++p) {
            const char z = 0;
            os.write(&z, 1);
        }
        const float weights[8] = {1.0f, 2.0f, 3.0f, 4.0f, -1.0f, -2.0f, -3.0f, -4.0f};
        os.write(reinterpret_cast<const char*>(weights), sizeof(weights));
    }

    hcs::inference::GgufTensorMap map;
    HCS_REQUIRE_OK(hcs::inference::inspectGgufTensors(tmp, &map));
    CHECK_EQ(map.tensors.size(), 1u);
    CHECK_EQ(map.tensors[0].name, std::string("blk.0.attn_norm.weight"));

    hcs::inference::TensorEditStats stats;
    HCS_REQUIRE_OK(hcs::inference::editGgufF32Tensor(tmp, "blk.0.attn_norm.weight",
                                                     2.0f, 0.0f, &stats));
    CHECK_EQ(stats.element_count, 8u);
    CHECK_NEAR(stats.l2_after, stats.l2_before * 2.0, 1e-4);

    /* Edited GGUF must still pass header inspection cleanly */
    hcs::inference::GgufInfo info;
    HCS_REQUIRE_OK(hcs::inference::inspectHeader(tmp, &info));
    CHECK_EQ(info.tensor_count, 1u);

    std::filesystem::remove(tmp);
}

HCS_TEST(v3_jspace_sae_encodes_topk_and_steers_activation)
{
    hcs::inference::JSpaceProjector sae(16, 64, 2026);
    sae.setFeatureLabel(7, "GoldenGateConcept");

    std::vector<float> act(16, 0.1f);
    std::vector<hcs::inference::JSpaceFeatureHit> before;
    HCS_REQUIRE_OK(sae.encodeTopK(act, 4, &before));
    CHECK(!before.empty());

    /* Steer feature 7 strongly upward and verify it becomes the dominant top-1 feature */
    HCS_REQUIRE_OK(sae.steerActivation(&act, 7, 5.0f));
    std::vector<hcs::inference::JSpaceFeatureHit> after;
    HCS_REQUIRE_OK(sae.encodeTopK(act, 4, &after));
    CHECK(!after.empty());
    CHECK_EQ(after[0].feature_id, 7u);
    CHECK_EQ(after[0].label, std::string("GoldenGateConcept"));
}
