#pragma once

#include "hcsuda/hcsuda.h"
#include "inference/gguf_editor/gguf_editor.h" /* GgufTensorMap / GgufTensorInfo */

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
std::string escapeJsonString(const std::string& text); /* RFC 8259 string escaping */
hcsResult load(const std::filesystem::path& path);

/*
 * Bounded, read-only inventory of one directory (non-recursive, max 512 files). Emits JSON with
 * file name, size, SHA-256 and header fields. Never opens anything outside the given directory and
 * never loads weights or runs inference.
 */
hcsResult scanDirectory(const std::filesystem::path& dir, std::string* outJson);

/*
 * V21-001: tensor-table reader for the adapter. Thin wrapper over the verified
 * gguf_editor parser (inspectGgufTensors) so REST/catalog consumers get the full
 * descriptor table (names, ggml dtype codes, dims, alignment, data_offset) from
 * one call. Fails closed identically to the editor parser.
 */
hcsResult readTensorTable(const std::filesystem::path& path, GgufTensorMap* outMap);

} // namespace hcs::inference
