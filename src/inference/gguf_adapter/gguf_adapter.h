#pragma once

#include "hcsuda/hcsuda.h"

#include <cstdint>
#include <filesystem>
#include <string>

namespace hcs::inference {

struct GgufInfo {
    uint32_t version = 0;         /* GGUF format version (2 or 3) */
    uint64_t tensor_count = 0;    /* header counter, not verified payload */
    uint64_t metadata_count = 0;  /* header counter, not verified payload */
    uint64_t file_bytes = 0;
};

/*
 * GGUF inspection and a deliberately unconfigured inference adapter. This module validates only
 * the file header; it does not map the model, allocate GPU memory, download weights or run
 * inference. `load` always fails closed until a real, user-approved backend is integrated.
 */
hcsResult inspectHeader(const std::filesystem::path& path, GgufInfo* out);
std::string toJson(const GgufInfo& info);
hcsResult load(const std::filesystem::path& path);

} // namespace hcs::inference
