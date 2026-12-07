#include "inference/gguf_adapter/gguf_adapter.h"

#include "core/internal.h"
#include "model_store/sha256.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <vector>

namespace hcs::inference {
namespace {

/* Minimum bytes consumed by one metadata key/value pair (u64 key length + u32 type +
 * at least one value byte) and by one tensor descriptor (u64 name length + u32 n_dims +
 * u32 dtype + u64 offset, allowing zero dims). Conservative lower bounds only. */
constexpr uint64_t kMinMetadataBytes = 13;
constexpr uint64_t kMinTensorBytes = 24;

uint32_t readU32(const unsigned char* p)
{
    return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) | (static_cast<uint32_t>(p[3]) << 24);
}

uint64_t readU64(const unsigned char* p)
{
    uint64_t value = 0;
    for (int i = 0; i < 8; ++i) value |= static_cast<uint64_t>(p[i]) << (8 * i);
    return value;
}

/* RFC 8259 string escaping. Control characters must become \uXXXX escapes; replacing
 * them with spaces silently collapses distinct model files onto the same reported name. */
std::string escapeJson(const std::string& text)
{
    std::string out;
    out.reserve(text.size() + 8);
    for (char c : text) {
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b"; break;
        case '\f': out += "\\f"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default: {
            const unsigned char byte = static_cast<unsigned char>(c);
            if (byte < 0x20) {
                static const char* kHex = "0123456789abcdef";
                out += "\\u00";
                out.push_back(kHex[(byte >> 4) & 0x0F]);
                out.push_back(kHex[byte & 0x0F]);
            } else {
                out.push_back(c); /* bytes >= 0x20 pass through as UTF-8 */
            }
            break;
        }
        }
    }
    return out;
}

} // namespace

std::string escapeJsonString(const std::string& text) { return escapeJson(text); }

hcsResult inspectHeader(const std::filesystem::path& path, GgufInfo* out)
{
    if (!out) {
        return fail(HCS_E_INVALID_ARGUMENT, "gguf.inspect", "output info is required");
    }
    *out = GgufInfo{};
    std::error_code ec;
    const auto size = std::filesystem::file_size(path, ec);
    if (ec) return fail(HCS_E_IO, "gguf.inspect", "cannot stat model file");
    if (size < 24) return fail(HCS_E_MODEL_CORRUPT, "gguf.inspect", "GGUF header is truncated");
    std::ifstream file(path, std::ios::binary);
    if (!file) return fail(HCS_E_IO, "gguf.inspect", "cannot open model file");
    unsigned char header[24]{};
    file.read(reinterpret_cast<char*>(header), sizeof(header));
    if (file.gcount() != static_cast<std::streamsize>(sizeof(header))) {
        return fail(HCS_E_MODEL_CORRUPT, "gguf.inspect", "GGUF header read failed");
    }
    if (header[0] != 'G' || header[1] != 'G' || header[2] != 'U' || header[3] != 'F') {
        return fail(HCS_E_MODEL_CORRUPT, "gguf.inspect", "not a GGUF file");
    }
    out->version = readU32(header + 4);
    if (out->version != 2 && out->version != 3) {
        return fail(HCS_E_MODEL_CORRUPT, "gguf.inspect", "unsupported GGUF version");
    }
    const uint64_t tensorCount = readU64(header + 8);
    const uint64_t metadataCount = readU64(header + 16);
    /* Every metadata key/value pair and every tensor descriptor occupies at least one
     * byte of the file. A header declaring more entries than the file has bytes is
     * malformed, no matter how plausible its magic and version look. Compare before
     * adding so a 64-bit counter cannot wrap the sum. */
    if (tensorCount > size || metadataCount > size - tensorCount) {
        return fail(HCS_E_MODEL_CORRUPT, "gguf.inspect",
                    "GGUF entry counts exceed the bytes available in the file");
    }
    uint64_t remaining = size - sizeof(header);
    if (metadataCount > remaining / kMinMetadataBytes) {
        return fail(HCS_E_MODEL_CORRUPT, "gguf.inspect",
                    "GGUF payload too small for the declared metadata entries");
    }
    remaining -= metadataCount * kMinMetadataBytes;
    if (tensorCount > remaining / kMinTensorBytes) {
        return fail(HCS_E_MODEL_CORRUPT, "gguf.inspect",
                    "GGUF payload too small for the declared tensor descriptors");
    }
    out->tensor_count = tensorCount;
    out->metadata_count = metadataCount;
    out->file_bytes = size;
    return HCS_SUCCESS;
}

std::string toJson(const GgufInfo& info)
{
    return "{\"format\":\"gguf\",\"version\":" + std::to_string(info.version) +
           ",\"tensor_count\":" + std::to_string(info.tensor_count) +
           ",\"metadata_count\":" + std::to_string(info.metadata_count) +
           ",\"file_bytes\":" + std::to_string(info.file_bytes) +
           ",\"runnable\":false,\"backend\":\"not_configured\"}";
}

hcsResult load(const std::filesystem::path& path)
{
    GgufInfo info;
    const hcsResult checked = inspectHeader(path, &info);
    if (checked != HCS_SUCCESS) return checked;
    return fail(HCS_E_UNSUPPORTED_FEATURE, "gguf.load",
                "GGUF inference backend is not configured; provide a user-approved local adapter "
                "and model before claiming inference");
}

hcsResult scanDirectory(const std::filesystem::path& dir, std::string* outJson)
{
    if (!outJson) return fail(HCS_E_INVALID_ARGUMENT, "gguf.scan", "output is required");
    outJson->clear();
    std::error_code ec;
    if (!std::filesystem::is_directory(dir, ec)) {
        return fail(HCS_E_IO, "gguf.scan", "directory does not exist");
    }
    std::vector<std::filesystem::path> files;
    for (std::filesystem::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        /* Never follow symlinks: a link inside the model folder must not be able to
         * read a file outside it (path-escaping control, AGENTS.md 11.1). */
        if (it->is_symlink(ec)) continue;
        if (!it->is_regular_file(ec)) continue;
        const auto path = it->path();
        std::string ext = path.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        if (ext != ".gguf") continue;
        files.push_back(path);
        if (files.size() >= 512) break;
    }
    if (ec) return fail(HCS_E_IO, "gguf.scan", "directory enumeration failed");
    std::sort(files.begin(), files.end());

    std::ostringstream json;
    json << "{\"directory\":\"" << escapeJson(dir.string()) << "\",\"count\":" << files.size()
         << ",\"files\":[";
    for (size_t i = 0; i < files.size(); ++i) {
        if (i) json << ',';
        const auto& path = files[i];
        GgufInfo info;
        const hcsResult status = inspectHeader(path, &info);
        json << "{\"file\":\"" << escapeJson(path.filename().string()) << "\",\"status\":\""
             << (status == HCS_SUCCESS ? "ok" : "invalid") << '"';
        if (status == HCS_SUCCESS) {
            uint64_t bytesRead = 0;
            const std::string hash = hcs::models::Sha256::hashFile(path.string(), &bytesRead);
            json << ",\"bytes\":" << info.file_bytes << ",\"sha256\":\"" << hash
                 << "\",\"version\":" << info.version << ",\"tensors\":" << info.tensor_count
                 << ",\"runnable\":false,\"backend\":\"not_configured\"";
        }
        json << '}';
    }
    json << "]}";
    *outJson = json.str();
    return HCS_SUCCESS;
}

/* V21-001: adapter-side tensor table over the verified editor parser. */
hcsResult readTensorTable(const std::filesystem::path& path, GgufTensorMap* outMap)
{
    if (!outMap) return fail(HCS_E_INVALID_ARGUMENT, "gguf.tensors", "output map is required");
    return inspectGgufTensors(path, outMap);
}

} // namespace hcs::inference
