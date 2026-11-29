#include "inference/gguf_adapter/gguf_adapter.h"

#include "core/internal.h"

#include <cstdio>
#include <fstream>

namespace hcs::inference {
namespace {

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

} // namespace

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
    out->tensor_count = readU64(header + 8);
    out->metadata_count = readU64(header + 16);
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

} // namespace hcs::inference
