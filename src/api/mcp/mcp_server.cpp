#include "api/mcp/mcp_server.h"

#include "core/internal.h"
#include "model_store/model_vault.h"
#include "service/settings.h"

#include <algorithm>
#include <filesystem>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace hcs::mcp {

const char* kProtocolVersion = "2025-11-25";

namespace {

std::string escape(const std::string& text)
{
    std::string out;
    for (char c : text) {
        if (c == '"' || c == '\\') {
            out.push_back('\\');
            out.push_back(c);
        } else if (static_cast<unsigned char>(c) < 0x20) {
            out.push_back(' ');
        } else {
            out.push_back(c);
        }
    }
    return out;
}

std::string quoted(const std::string& key, const std::string& value)
{
    return "\"" + key + "\":\"" + escape(value) + "\"";
}

/* Extracts the first quoted string following `"key":`. Sufficient for our own request
 * shapes; unusual nesting is rejected by the caller through input-size and depth limits. */
std::string stringField(const std::string& text, const std::string& key)
{
    const std::string needle = "\"" + key + "\":";
    const size_t start = text.find(needle);
    if (start == std::string::npos) {
        return {};
    }
    size_t i = start + needle.size();
    while (i < text.size() && std::isspace(static_cast<unsigned char>(text[i]))) {
        ++i;
    }
    if (i >= text.size() || text[i] != '"') {
        return {};
    }
    ++i;
    std::string value;
    for (; i < text.size(); ++i) {
        if (text[i] == '\\' && i + 1 < text.size()) {
            value.push_back(text[++i]);
        } else if (text[i] == '"') {
            break;
        } else {
            value.push_back(text[i]);
        }
    }
    return value;
}

/* Locate a field's value only at the requested brace depth: depth 1 for the JSON-RPC
 * envelope, depth 2 for `params`. A nested key inside `arguments` must never shadow one
 * of those fields. */
size_t keyValueStart(const std::string& text, const std::string& key, int targetDepth)
{
    const std::string needle = "\"" + key + "\"";
    int depth = 0;
    bool inString = false;
    bool escaped = false;
    for (size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (inString) {
            if (escaped) {
                escaped = false;
            } else if (c == '\\') {
                escaped = true;
            } else if (c == '"') {
                inString = false;
            }
            continue;
        }
        if (c == '"') {
            if (depth == targetDepth && text.compare(i, needle.size(), needle) == 0) {
                size_t k = i + needle.size();
                while (k < text.size() && std::isspace(static_cast<unsigned char>(text[k]))) {
                    ++k;
                }
                if (k < text.size() && text[k] == ':') {
                    ++k;
                    while (k < text.size() && std::isspace(static_cast<unsigned char>(text[k]))) {
                        ++k;
                    }
                    return k;
                }
            }
            inString = true;
            continue;
        }
        if (c == '{' || c == '[') {
            ++depth;
        } else if (c == '}' || c == ']') {
            --depth;
        }
    }
    return std::string::npos;
}

std::string stringAt(const std::string& text, size_t pos)
{
    if (pos == std::string::npos || pos >= text.size() || text[pos] != '"') {
        return {};
    }
    ++pos;
    std::string value;
    for (; pos < text.size(); ++pos) {
        if (text[pos] == '\\' && pos + 1 < text.size()) {
            value.push_back(text[++pos]);
        } else if (text[pos] == '"') {
            break;
        } else {
            value.push_back(text[pos]);
        }
    }
    return value;
}

std::string idField(const std::string& text)
{
    const size_t start = keyValueStart(text, "id", 1);
    if (start == std::string::npos) {
        return "null";
    }
    size_t i = start;
    while (i < text.size() && std::isspace(static_cast<unsigned char>(text[i]))) {
        ++i;
    }
    if (i < text.size() && text[i] == '"') {
        return "\"" + escape(stringAt(text, i)) + "\"";
    }
    std::string number;
    for (; i < text.size() && (std::isdigit(static_cast<unsigned char>(text[i])) ||
                               text[i] == '-');
         ++i) {
        number.push_back(text[i]);
    }
    /* Echo only canonical JSON integers. "-" , "01" and "1-2" used to be copied verbatim
     * into the reply, which made the response invalid JSON. */
    bool valid = !number.empty();
    size_t digits = 0;
    for (size_t k = 0; valid && k < number.size(); ++k) {
        if (number[k] == '-') {
            if (k != 0) valid = false;
        } else {
            ++digits;
        }
    }
    if (digits == 0 || (number.size() > 1 && number[0] == '0')) {
        valid = false;
    }
    return valid ? number : "null";
}

std::string reply(const std::string& id, const std::string& result)
{
    return "{\"jsonrpc\":\"2.0\",\"id\":" + id + ",\"result\":" + result + "}";
}

std::string errorReply(const std::string& id, int code, const std::string& message)
{
    return "{\"jsonrpc\":\"2.0\",\"id\":" + id + ",\"error\":{\"code\":" +
           std::to_string(code) + ",\"message\":\"" + escape(message) + "\"}}";
}

std::string toolsList()
{
    return "{\"tools\":["
           "{\"name\":\"hcsuda_status\",\"description\":\"Runtime version, device count and "
           "actual backend indicators\",\"inputSchema\":{\"type\":\"object\",\"properties\":{}}},"
           "{\"name\":\"hcsuda_list_devices\",\"description\":\"Inventory of Vulkan and CPU "
           "devices with capability tiers\",\"inputSchema\":{\"type\":\"object\","
           "\"properties\":{}}},"
           "{\"name\":\"hcsuda_get_memory_budget\",\"description\":\"Reported heaps, budgets "
           "and usage (no invented VRAM size)\",\"inputSchema\":{\"type\":\"object\","
           "\"properties\":{}}},"
           "{\"name\":\"hcsuda_get_diagnostics\",\"description\":\"Sanitized version and "
            "capability report\",\"inputSchema\":{\"type\":\"object\",\"properties\":{}}},"
            "{\"name\":\"hcsuda_list_models\",\"description\":\"Safe metadata of the locally "
            "indexed model catalog; no file contents or paths are exposed\","
            "\"inputSchema\":{\"type\":\"object\",\"properties\":{}}},"
            "{\"name\":\"hcsuda_get_compatibility_report\",\"description\":\"Static, read-only "
            "CUDA migration scope report; no file access and no code execution\","
            "\"inputSchema\":{\"type\":\"object\",\"properties\":{}}},"
            "{\"name\":\"hcsuda_inspect_model\",\"description\":\"Safe catalog metadata for a "
            "model_id; never opens files or exposes paths\",\"inputSchema\":{\"type\":\"object\","
            "\"properties\":{\"model_id\":{\"type\":\"string\"}}}}"
            "]}";
}

std::string compatibilityPayload()
{
    return "{\"product\":\"HCSUDA\",\"version\":\"" + std::string(hcsGetVersionString()) +
            "\",\"translation\":{\"status\":\"supported_subset\",\"shapes\":13,"
           "\"index_models\":[\"1d_flat\",\"2d_row_major\"],"
           "\"binary_inspection\":[\"elf_cubin\",\"fatbin\",\"ptx_text\"],"
           "\"unsupported\":[\"cubin_sass_execution\",\"ptx_import\",\"general_cuda_compilation\","
           "\"cuda_library_abi\"],"
           "\"note\":\"Cross-vendor Vulkan runtime with a CUDA-source migration subset; not "
           "NVIDIA CUDA\"}}";
}

std::string modelsPayload()
{
    hcs::service::SettingsStore settings(std::filesystem::path{});
    (void)settings.load();
    const std::string& root = settings.get().modelDir;
    std::string json = "{\"configured\":" + std::string(root.empty() ? "false" : "true") +
                       ",\"models\":[";
    if (!root.empty()) {
        hcs::models::ModelVault vault(root);
        std::vector<hcs::models::ModelEntry> entries;
        if (vault.list(&entries) == HCS_SUCCESS) {
            for (size_t i = 0; i < entries.size(); ++i) {
                if (i) json += ",";
                const auto& entry = entries[i];
                json += "{\"id\":\"" + escape(entry.id) + "\",\"name\":\"" +
                        escape(entry.name) + "\",\"format\":\"" + escape(entry.format) +
                        "\",\"size_bytes\":" + std::to_string(entry.size_bytes) +
                        ",\"hash_verified\":" + (entry.hash_verified ? "true" : "false") +
                        ",\"runnable\":false}";
            }
        }
    }
    return json + "]}";
}

std::string inspectModelPayload(const std::string& modelId)
{
    if (modelId.empty()) {
        return "{\"found\":false,\"note\":\"model_id is required\"}";
    }
    hcs::service::SettingsStore settings(std::filesystem::path{});
    (void)settings.load();
    const std::string& root = settings.get().modelDir;
    if (root.empty()) {
        return "{\"found\":false,\"model_id\":\"" + escape(modelId) +
               "\",\"note\":\"no model directory configured\"}";
    }
    hcs::models::ModelVault vault(root);
    std::vector<hcs::models::ModelEntry> entries;
    if (vault.list(&entries) != HCS_SUCCESS) {
        return "{\"found\":false,\"model_id\":\"" + escape(modelId) + "\"}";
    }
    for (const auto& entry : entries) {
        if (entry.id == modelId) {
            return "{\"found\":true,\"id\":\"" + escape(entry.id) + "\",\"name\":\"" +
                   escape(entry.name) + "\",\"format\":\"" + escape(entry.format) +
                   "\",\"size_bytes\":" + std::to_string(entry.size_bytes) +
                   ",\"hash_verified\":" + (entry.hash_verified ? "true" : "false") +
                   ",\"runnable\":false,\"note\":\"metadata only; no paths or file contents\"}";
        }
    }
    return "{\"found\":false,\"model_id\":\"" + escape(modelId) + "\"}";
}

std::string statusPayload()
{
    uint32_t count = 0;
    const hcsResult result = hcsEnumerateDevices(nullptr, &count);
    std::string json = "{";
    json += quoted("product", HCS_PRODUCT_NAME) + ",";
    json += quoted("version", hcsGetVersionString()) + ",";
    json += quoted("api_version", std::to_string(hcsGetApiVersion())) + ",";
    json += "\"device_count\":" + std::to_string(count);
    if (result != HCS_SUCCESS) {
        json += "," + quoted("enumeration_error", hcsResultString(result));
    }
    json += "}";
    return json;
}

std::string devicesPayload()
{
    uint32_t count = 0;
    hcsResult result = hcsEnumerateDevices(nullptr, &count);
    if (result != HCS_SUCCESS || count == 0) {
        return "{\"devices\":[]}";
    }
    std::vector<hcsDeviceInfo> infos(count);
    if (hcsEnumerateDevices(infos.data(), &count) != HCS_SUCCESS) {
        return "{\"devices\":[]}";
    }
    std::string json = "{\"devices\":[";
    for (uint32_t i = 0; i < count; ++i) {
        if (i) {
            json += ",";
        }
        hcsDeviceCaps caps{};
        caps.struct_size = sizeof(caps);
        hcsDevice device = nullptr;
        if (hcsGetDevice(i, &device) == HCS_SUCCESS) {
            hcsGetDeviceCaps(device, &caps);
        }
        json += "{";
        json += quoted("name", infos[i].name) + ",";
        json += quoted("backend", hcsBackendName(infos[i].backend)) + ",";
        json += quoted("kind", hcsDeviceKindName(infos[i].kind)) + ",";
        json += quoted("vendor", infos[i].vendor) + ",";
        json += "\"capabilities\":" + std::to_string(caps.capabilities) + "}";
    }
    json += "]}";
    return json;
}

std::string budgetPayload()
{
    uint32_t count = 0;
    if (hcsEnumerateDevices(nullptr, &count) != HCS_SUCCESS) {
        return "{\"devices\":[]}";
    }
    std::string json = "{\"devices\":[";
    for (uint32_t i = 0; i < count; ++i) {
        hcsDevice device = nullptr;
        if (hcsGetDevice(i, &device) != HCS_SUCCESS) {
            continue;
        }
        hcsMemoryBudget budget{};
        budget.struct_size = sizeof(budget);
        if (hcsGetMemoryBudget(device, &budget) != HCS_SUCCESS) {
            continue;
        }
        if (json.back() != '[') {
            json += ",";
        }
        json += "{\"index\":" + std::to_string(i) +
                ",\"heap_bytes\":" + std::to_string(budget.heap_bytes) +
                ",\"budget_bytes\":" + std::to_string(budget.budget_bytes) +
                ",\"usage_bytes\":" + std::to_string(budget.usage_bytes) +
                ",\"note\":\"driver-reported; not a VRAM size\"}";
    }
    json += "]}";
    return json;
}

bool tooDeep(const std::string& text)
{
    int depth = 0;
    for (char c : text) {
        if (c == '{' || c == '[') {
            if (++depth > 32) {
                return true;
            }
        } else if (c == '}' || c == ']') {
            --depth;
        }
    }
    return false;
}

/* Minimal structural check for a bounded JSON object. The server deliberately does not
 * carry a full JSON parser, but JSON-RPC 2.0 requires -32700 (parse error) for input that
 * is not JSON at all. This verifies only what the handler depends on: the message is an
 * object, braces/quotes are balanced and no control characters appear inside strings.
 * It never allocates and never recurses. */
bool looksLikeJsonObject(const std::string& text)
{
    size_t i = 0;
    while (i < text.size() && std::isspace(static_cast<unsigned char>(text[i]))) {
        ++i;
    }
    if (i >= text.size() || text[i] != '{') {
        return false;
    }
    int depth = 0;
    bool inString = false;
    bool escaped = false;
    for (; i < text.size(); ++i) {
        const char c = text[i];
        if (inString) {
            if (escaped) {
                escaped = false;
            } else if (c == '\\') {
                escaped = true;
            } else if (c == '"') {
                inString = false;
            } else if (static_cast<unsigned char>(c) < 0x20) {
                return false; /* raw control character is invalid JSON */
            }
            continue;
        }
        if (c == '"') {
            inString = true;
        } else if (c == '{' || c == '[') {
            ++depth;
        } else if (c == '}' || c == ']') {
            if (--depth < 0) {
                return false;
            }
            if (depth == 0) {
                /* Only trailing whitespace may follow the top-level object. */
                for (size_t rest = i + 1; rest < text.size(); ++rest) {
                    if (!std::isspace(static_cast<unsigned char>(text[rest]))) {
                        return false;
                    }
                }
                return true;
            }
        }
    }
    return false; /* unterminated */
}

} // namespace

std::string handle(const std::string& line)
{
    if (line.empty() || line.size() > kMaxMessageBytes) {
        return errorReply("null", -32600, "invalid request size");
    }
    if (tooDeep(line)) {
        return errorReply("null", -32600, "JSON nesting exceeds the limit");
    }
    size_t first = 0;
    while (first < line.size() && std::isspace(static_cast<unsigned char>(line[first]))) {
        ++first;
    }
    if (first < line.size() && line[first] == '[') {
        return errorReply("null", -32600, "JSON-RPC batch requests are not supported");
    }
    if (!looksLikeJsonObject(line)) {
        return errorReply("null", -32700, "parse error: message is not a JSON object");
    }
    if (stringAt(line, keyValueStart(line, "jsonrpc", 1)) != "2.0") {
        return errorReply("null", -32600,
                          "invalid JSON-RPC 2.0 request envelope (single object, version 2.0)");
    }
    const std::string method = stringAt(line, keyValueStart(line, "method", 1));
    const std::string id = idField(line);
    if (method.empty()) {
        return errorReply(id, -32600, "missing method");
    }

    if (method == "initialize") {
        return reply(id, "{\"protocolVersion\":\"" + std::string(kProtocolVersion) +
                             "\",\"capabilities\":{\"tools\":{}},\"serverInfo\":{" +
                             quoted("name", "hcsbridge-mcp") + "," +
                             quoted("version", hcsGetVersionString()) + "}}");
    }
    if (method == "notifications/initialized") {
        return {}; /* notifications have no reply, ever */
    }
    if (method == "tools/list") {
        return reply(id, toolsList());
    }
    if (method == "tools/call") {
        const size_t nameStart = keyValueStart(line, "name", 2);
        if (nameStart == std::string::npos || nameStart >= line.size() ||
            line[nameStart] != '"') {
            return errorReply(id, -32602, "tools/call requires a string \"name\"");
        }
        const size_t argsStart = keyValueStart(line, "arguments", 2);
        if (argsStart != std::string::npos &&
            (argsStart >= line.size() || line[argsStart] != '{')) {
            return errorReply(id, -32602, "tools/call \"arguments\" must be an object");
        }
        const std::string name = stringAt(line, nameStart);
        std::string payload;
        if (name.empty()) {
            /* JSON-RPC 2.0: a structurally valid request with a missing required
             * parameter is -32602 (invalid params), not -32601 (method not found). */
            return errorReply(id, -32602, "tools/call requires a non-empty \\\"name\\\" string");
        }
        if (name == "hcsuda_status") {
            payload = statusPayload();
        } else if (name == "hcsuda_list_devices") {
            payload = devicesPayload();
        } else if (name == "hcsuda_get_memory_budget") {
            payload = budgetPayload();
        } else if (name == "hcsuda_get_diagnostics") {
            payload = statusPayload();
        } else if (name == "hcsuda_list_models") {
            payload = modelsPayload();
        } else if (name == "hcsuda_get_compatibility_report") {
            payload = compatibilityPayload();
        } else if (name == "hcsuda_inspect_model") {
            payload = inspectModelPayload(stringField(line, "model_id"));
        } else {
            return errorReply(id, -32601, "unknown tool: " + name);
        }
        return reply(id, "{\"content\":[{\"type\":\"text\",\"text\":\"" + escape(payload) +
                             "\"}],\"isError\":false}");
    }
    if (method == "resources/list") {
        return reply(id, "{\"resources\":[]}");
    }
    if (method == "prompts/list") {
        return reply(id, "{\"prompts\":[]}");
    }
    return errorReply(id, -32601, "method not found: " + method);
}

} // namespace hcs::mcp
