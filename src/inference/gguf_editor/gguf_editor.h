#pragma once

#include "hcsuda/hcsuda.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace hcs::inference {

struct GgufTensorInfo {
    std::string name;
    std::vector<uint64_t> dims;
    uint32_t ggml_type = 0;  /* 0=F32, 1=F16, 2=Q4_0, 8=Q8_0, 12=Q4_K, etc. */
    uint64_t offset = 0;     /* relative to tensor data section start */
};

struct GgufTensorMap {
    uint32_t version = 0;
    uint64_t alignment = 32;
    uint64_t data_offset = 0;
    std::vector<GgufTensorInfo> tensors;
};

struct TensorEditStats {
    std::string tensor_name;
    uint64_t element_count = 0;
    double l2_before = 0.0;
    double l2_after = 0.0;
};

/*
 * Bounded GGUF v2/v3 tensor-table parser. Never allocates for tensor payloads;
 * enforces strict bounds on string lengths, KV counts, and tensor counts.
 */
hcsResult inspectGgufTensors(const std::filesystem::path& path, GgufTensorMap* out);
std::string tensorsToJson(const GgufTensorMap& map, size_t max_items = 64);

/*
 * Bounded in-place F32 tensor weight editor (scale + bias + clamp).
 * Validates bounds against file size before reading/writing.
 */
hcsResult editGgufF32Tensor(const std::filesystem::path& path,
                            const std::string& tensor_name,
                            float scale,
                            float bias,
                            TensorEditStats* out_stats);

/*
 * J-Space Sparse Autoencoder (SAE) Feature Projector & Live Activation Steering.
 * Maps dense residual-stream activations into sparse monosemantic feature
 * coordinates and supports live feature amplification/suppression.
 */
struct JSpaceFeatureHit {
    uint32_t feature_id = 0;
    float activation = 0.0f;
    std::string label;
};

class JSpaceProjector {
public:
    JSpaceProjector(uint32_t d_model, uint32_t d_sae, uint64_t seed = 2026);

    void setFeatureLabel(uint32_t feature_id, std::string label);

    hcsResult encodeTopK(const std::vector<float>& activation,
                         uint32_t top_k,
                         std::vector<JSpaceFeatureHit>* out_hits) const;

    hcsResult steerActivation(std::vector<float>* io_activation,
                              uint32_t feature_id,
                              float strength) const;

    static std::string hitsToJson(const std::vector<JSpaceFeatureHit>& hits);

    uint32_t dModel() const { return d_model_; }
    uint32_t dSae() const { return d_sae_; }

private:
    uint32_t d_model_ = 0;
    uint32_t d_sae_ = 0;
    std::vector<float> w_enc_;   /* [d_sae x d_model] */
    std::vector<float> w_dec_;   /* [d_sae x d_model] unit-norm feature directions */
    std::vector<std::string> labels_;
};

} // namespace hcs::inference
