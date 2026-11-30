#include "inference/gguf_editor/gguf_editor.h"

#include "core/internal.h"
#include "inference/gguf_adapter/gguf_adapter.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <random>
#include <sstream>

namespace hcs::inference {
namespace {

constexpr uint32_t kGgufMagic = 0x46554747u; /* "GGUF" little-endian */
constexpr uint64_t kMaxKvCount = 65536;
constexpr uint64_t kMaxTensorCount = 65536;
constexpr uint64_t kMaxStringBytes = 16ull << 20;
constexpr uint64_t kMaxArrayLen = 1ull << 20;
constexpr uint32_t kMaxTensorDims = 8;

template <typename T>
bool readPod(std::istream& is, T* out)
{
    return static_cast<bool>(is.read(reinterpret_cast<char*>(out), sizeof(T)));
}

bool readGgufString(std::istream& is, std::string* out)
{
    uint64_t len = 0;
    if (!readPod(is, &len) || len > kMaxStringBytes) return false;
    out->resize(static_cast<size_t>(len));
    if (len == 0) return true;
    return static_cast<bool>(is.read(out->data(), static_cast<std::streamsize>(len)));
}

bool skipGgufValue(std::istream& is, uint32_t vtype, uint32_t depth = 0)
{
    if (depth > 8) return false;
    switch (vtype) {
    case 0: case 1: case 7: { uint8_t v; return readPod(is, &v); }
    case 2: case 3: { uint16_t v; return readPod(is, &v); }
    case 4: case 5: case 6: { uint32_t v; return readPod(is, &v); }
    case 10: case 11: case 12: { uint64_t v; return readPod(is, &v); }
    case 8: { std::string s; return readGgufString(is, &s); }
    case 9: {
        uint32_t elem_type = 0;
        uint64_t count = 0;
        if (!readPod(is, &elem_type) || !readPod(is, &count) || count > kMaxArrayLen) return false;
        for (uint64_t i = 0; i < count; ++i) {
            if (!skipGgufValue(is, elem_type, depth + 1)) return false;
        }
        return true;
    }
    default:
        return false;
    }
}

uint64_t alignUp(uint64_t offset, uint64_t align)
{
    if (align == 0) return offset;
    const uint64_t rem = offset % align;
    return rem == 0 ? offset : (offset + (align - rem));
}

} // namespace

hcsResult inspectGgufTensors(const std::filesystem::path& path, GgufTensorMap* out)
{
    if (!out) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "inspectGgufTensors", "out is null");
    }
    std::ifstream is(path, std::ios::binary);
    if (!is.is_open()) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "inspectGgufTensors",
                         "cannot open file: " + path.string());
    }

    uint32_t magic = 0;
    uint32_t version = 0;
    uint64_t tensor_count = 0;
    uint64_t kv_count = 0;
    if (!readPod(is, &magic) || magic != kGgufMagic ||
        !readPod(is, &version) || (version < 2 || version > 3) ||
        !readPod(is, &tensor_count) || tensor_count > kMaxTensorCount ||
        !readPod(is, &kv_count) || kv_count > kMaxKvCount) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "inspectGgufTensors", "invalid GGUF header");
    }

    GgufTensorMap map;
    map.version = version;
    map.alignment = 32;

    for (uint64_t i = 0; i < kv_count; ++i) {
        std::string key;
        uint32_t vtype = 0;
        if (!readGgufString(is, &key) || !readPod(is, &vtype)) {
            return hcs::fail(HCS_E_INVALID_ARGUMENT, "inspectGgufTensors", "corrupt GGUF KV entry");
        }
        if (key == "general.alignment" && vtype == 4) {
            uint32_t a = 32;
            if (!readPod(is, &a)) return hcs::fail(HCS_E_INVALID_ARGUMENT, "inspectGgufTensors", "bad alignment");
            if (a > 0 && (a & (a - 1)) == 0) map.alignment = a;
        } else {
            if (!skipGgufValue(is, vtype)) {
                return hcs::fail(HCS_E_INVALID_ARGUMENT, "inspectGgufTensors", "corrupt GGUF KV value");
            }
        }
    }

    map.tensors.reserve(static_cast<size_t>(tensor_count));
    for (uint64_t i = 0; i < tensor_count; ++i) {
        GgufTensorInfo ti;
        uint32_t n_dims = 0;
        if (!readGgufString(is, &ti.name) ||
            !readPod(is, &n_dims) || n_dims == 0 || n_dims > kMaxTensorDims) {
            return hcs::fail(HCS_E_INVALID_ARGUMENT, "inspectGgufTensors", "corrupt GGUF tensor info");
        }
        ti.dims.resize(n_dims);
        for (uint32_t d = 0; d < n_dims; ++d) {
            if (!readPod(is, &ti.dims[d])) {
                return hcs::fail(HCS_E_INVALID_ARGUMENT, "inspectGgufTensors", "corrupt tensor dims");
            }
        }
        if (!readPod(is, &ti.ggml_type) || !readPod(is, &ti.offset)) {
            return hcs::fail(HCS_E_INVALID_ARGUMENT, "inspectGgufTensors", "corrupt tensor tail");
        }
        map.tensors.push_back(std::move(ti));
    }

    const auto pos = is.tellg();
    if (pos < 0) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "inspectGgufTensors", "tellg failed");
    }
    map.data_offset = alignUp(static_cast<uint64_t>(pos), map.alignment);
    *out = std::move(map);
    return HCS_SUCCESS;
}

std::string tensorsToJson(const GgufTensorMap& map, size_t max_items)
{
    std::ostringstream oss;
    oss << "{\"version\":" << map.version
        << ",\"alignment\":" << map.alignment
        << ",\"data_offset\":" << map.data_offset
        << ",\"tensor_count\":" << map.tensors.size()
        << ",\"tensors\":[";
    const size_t n = std::min(map.tensors.size(), max_items);
    for (size_t i = 0; i < n; ++i) {
        const auto& t = map.tensors[i];
        if (i > 0) oss << ",";
        oss << "{\"name\":\"" << escapeJsonString(t.name) << "\","
            << "\"type\":" << t.ggml_type << ","
            << "\"offset\":" << t.offset << ","
            << "\"dims\":[";
        for (size_t d = 0; d < t.dims.size(); ++d) {
            if (d > 0) oss << ",";
            oss << t.dims[d];
        }
        oss << "]}";
    }
    oss << "]}";
    return oss.str();
}

hcsResult editGgufF32Tensor(const std::filesystem::path& path,
                            const std::string& tensor_name,
                            float scale,
                            float bias,
                            TensorEditStats* out_stats)
{
    GgufTensorMap map;
    const hcsResult r = inspectGgufTensors(path, &map);
    if (r != HCS_SUCCESS) return r;

    const GgufTensorInfo* target = nullptr;
    for (const auto& t : map.tensors) {
        if (t.name == tensor_name) {
            target = &t;
            break;
        }
    }
    if (!target) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "editGgufF32Tensor",
                         "tensor not found: " + tensor_name);
    }
    if (target->ggml_type != 0) {
        return hcs::fail(HCS_E_UNSUPPORTED_FEATURE, "editGgufF32Tensor",
                         "only F32 tensors (type 0) are editable in-place");
    }

    uint64_t elem_count = 1;
    for (uint64_t d : target->dims) elem_count *= d;
    if (elem_count == 0 || elem_count > (16ull << 20)) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "editGgufF32Tensor", "tensor element count out of bounds");
    }

    const uint64_t byte_offset = map.data_offset + target->offset;
    const uint64_t byte_size = elem_count * sizeof(float);

    std::error_code ec;
    const uint64_t fsize = std::filesystem::file_size(path, ec);
    if (ec || byte_offset > fsize || byte_size > fsize - byte_offset) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "editGgufF32Tensor", "tensor payload exceeds file size");
    }

    std::fstream fs(path, std::ios::in | std::ios::out | std::ios::binary);
    if (!fs.is_open()) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "editGgufF32Tensor", "cannot open file for read/write");
    }

    std::vector<float> buf(static_cast<size_t>(elem_count));
    fs.seekg(static_cast<std::streamoff>(byte_offset), std::ios::beg);
    fs.read(reinterpret_cast<char*>(buf.data()), static_cast<std::streamsize>(byte_size));
    if (!fs) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "editGgufF32Tensor", "failed reading tensor payload");
    }

    double l2_before = 0.0;
    double l2_after = 0.0;
    for (float& v : buf) {
        l2_before += static_cast<double>(v) * static_cast<double>(v);
        v = v * scale + bias;
        l2_after += static_cast<double>(v) * static_cast<double>(v);
    }

    fs.seekp(static_cast<std::streamoff>(byte_offset), std::ios::beg);
    fs.write(reinterpret_cast<const char*>(buf.data()), static_cast<std::streamsize>(byte_size));
    if (!fs) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "editGgufF32Tensor", "failed writing tensor payload");
    }

    if (out_stats) {
        out_stats->tensor_name = tensor_name;
        out_stats->element_count = elem_count;
        out_stats->l2_before = std::sqrt(l2_before);
        out_stats->l2_after = std::sqrt(l2_after);
    }
    return HCS_SUCCESS;
}

JSpaceProjector::JSpaceProjector(uint32_t d_model, uint32_t d_sae, uint64_t seed)
    : d_model_(d_model), d_sae_(d_sae),
      w_enc_(size_t(d_sae) * d_model, 0.0f),
      w_dec_(size_t(d_sae) * d_model, 0.0f),
      labels_(d_sae)
{
    std::mt19937_64 rng(seed);
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
    for (uint32_t f = 0; f < d_sae_; ++f) {
        double norm2 = 0.0;
        for (uint32_t j = 0; j < d_model_; ++j) {
            const float v = dist(rng);
            w_enc_[size_t(f) * d_model_ + j] = v;
            norm2 += static_cast<double>(v) * static_cast<double>(v);
        }
        const float inv = (norm2 > 0.0) ? static_cast<float>(1.0 / std::sqrt(norm2)) : 0.0f;
        for (uint32_t j = 0; j < d_model_; ++j) {
            w_enc_[size_t(f) * d_model_ + j] *= inv;
            w_dec_[size_t(f) * d_model_ + j] = w_enc_[size_t(f) * d_model_ + j];
        }
        labels_[f] = "feature_" + std::to_string(f);
    }
}

void JSpaceProjector::setFeatureLabel(uint32_t feature_id, std::string label)
{
    if (feature_id < labels_.size()) {
        labels_[feature_id] = std::move(label);
    }
}

hcsResult JSpaceProjector::encodeTopK(const std::vector<float>& activation,
                                      uint32_t top_k,
                                      std::vector<JSpaceFeatureHit>* out_hits) const
{
    if (!out_hits || activation.size() != d_model_ || d_model_ == 0 || d_sae_ == 0) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "JSpaceProjector::encodeTopK",
                         "invalid activation dimension or null output");
    }
    std::vector<JSpaceFeatureHit> active;
    active.reserve(d_sae_);
    for (uint32_t f = 0; f < d_sae_; ++f) {
        float dot = 0.0f;
        const size_t base = size_t(f) * d_model_;
        for (uint32_t j = 0; j < d_model_; ++j) {
            dot += w_enc_[base + j] * activation[j];
        }
        if (dot > 0.0f) {
            active.push_back(JSpaceFeatureHit{f, dot, labels_[f]});
        }
    }
    std::sort(active.begin(), active.end(),
              [](const JSpaceFeatureHit& a, const JSpaceFeatureHit& b) {
                  return a.activation > b.activation;
              });
    if (active.size() > top_k) {
        active.resize(top_k);
    }
    *out_hits = std::move(active);
    return HCS_SUCCESS;
}

hcsResult JSpaceProjector::steerActivation(std::vector<float>* io_activation,
                                           uint32_t feature_id,
                                           float strength) const
{
    if (!io_activation || io_activation->size() != d_model_ || feature_id >= d_sae_) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "JSpaceProjector::steerActivation",
                         "invalid activation vector or feature_id");
    }
    const size_t base = size_t(feature_id) * d_model_;
    for (uint32_t j = 0; j < d_model_; ++j) {
        (*io_activation)[j] += strength * w_dec_[base + j];
    }
    return HCS_SUCCESS;
}

std::string JSpaceProjector::hitsToJson(const std::vector<JSpaceFeatureHit>& hits)
{
    std::ostringstream oss;
    oss << "[";
    for (size_t i = 0; i < hits.size(); ++i) {
        if (i > 0) oss << ",";
        oss << "{\"feature_id\":" << hits[i].feature_id
            << ",\"activation\":" << hits[i].activation
            << ",\"label\":\"" << escapeJsonString(hits[i].label) << "\"}";
    }
    oss << "]";
    return oss.str();
}

} // namespace hcs::inference
