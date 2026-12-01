#include "api/mcp/mcp_server.h"

#include "core/internal.h"
#include "inference/image_studio/image_studio.h"
#include "inference/runtime/inference_runtime.h"
#include "model_store/model_vault.h"
#include "service/settings.h"
#include "translation/cuda_source/translator.h"

#include <algorithm>
#include <filesystem>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

namespace hcs::mcp {

const char* kProtocolVersion = "2025-11-25";

namespace {

constexpr const char* kModernProtocolVersion = "2026-07-28";
constexpr const char* kVersionKey = "io.modelcontextprotocol/protocolVersion";
constexpr const char* kCapabilitiesKey = "io.modelcontextprotocol/clientCapabilities";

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

std::string_view objectAt(std::string_view text, size_t start)
{
    if (start >= text.size() || text[start] != '{') {
        return {};
    }
    unsigned depth = 1;
    bool inString = false;
    for (size_t i = start + 1; i < text.size(); ++i) {
        const char c = text[i];
        if (inString) {
            if (c == '\\') {
                ++i;
            } else if (c == '"') {
                inString = false;
            }
        } else if (c == '"') {
            inString = true;
        } else if (c == '{') {
            ++depth;
        } else if (c == '}' && --depth == 0) {
            return text.substr(start, i - start + 1);
        }
    }
    return {};
}

/* Locate a direct field of the supplied object without looking in nested objects. */
size_t keyValueStart(std::string_view text, const std::string& key)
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
            if (depth == 1 && text.compare(i, needle.size(), needle) == 0) {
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

std::string stringAt(std::string_view text, size_t pos)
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
    const size_t start = keyValueStart(text, "id");
    if (start == std::string::npos) {
        return "null";
    }
    size_t i = start;
    while (i < text.size() && std::isspace(static_cast<unsigned char>(text[i]))) {
        ++i;
    }
    if (i < text.size() && text[i] == '"') {
        const size_t quotedStart = i++;
        for (; i < text.size(); ++i) {
            if (text[i] == '\\') {
                ++i;
            } else if (text[i] == '"') {
                return text.substr(quotedStart, i - quotedStart + 1);
            }
        }
        return "null";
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
    if (i < text.size() && text[i] != ',' && text[i] != '}' &&
        !std::isspace(static_cast<unsigned char>(text[i]))) {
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

std::string serverInfo()
{
    return "{" + quoted("name", "hcsbridge-mcp") + "," +
           quoted("version", hcsGetVersionString()) + "}";
}

std::string supportedVersions(bool allowLegacy)
{
    std::string versions = "[\"" + std::string(kModernProtocolVersion) + "\"";
    if (allowLegacy) {
        versions += ",\"" + std::string(kProtocolVersion) + "\"";
    }
    return versions + "]";
}

std::string modernReply(const std::string& id, const std::string& result, bool cacheable = false)
{
    const std::string cache = cacheable ? "\"cacheScope\":\"public\",\"ttlMs\":0," : "";
    return reply(id, "{\"resultType\":\"complete\",\"_meta\":{\"io.modelcontextprotocol/serverInfo\":" +
                         serverInfo() + "}," + cache + result.substr(1));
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
            "\"properties\":{\"model_id\":{\"type\":\"string\"}}}},"
            "{\"name\":\"hcsuda_probe_backends\",\"description\":\"Probe Vulkan/CPU device, "
            "UMA budget, and available inference backends\",\"inputSchema\":{\"type\":\"object\",\"properties\":{}}},"
            "{\"name\":\"hcsuda_image_autofit\",\"description\":\"Compute 16px-aligned ImageStudio "
            "diffusion dimensions without aspect distortion\",\"inputSchema\":{\"type\":\"object\","
            "\"properties\":{\"width\":{\"type\":\"integer\"},\"height\":{\"type\":\"integer\"}}}},"
            "{\"name\":\"hcsuda_translate_cuda\",\"description\":\"Translate a small CUDA kernel "
            "snippet to HCSIR/GLSL compatibility report\",\"inputSchema\":{\"type\":\"object\","
            "\"properties\":{\"source\":{\"type\":\"string\"}}}},"
            "{\"name\":\"hcsuda_vlm_capabilities\",\"description\":\"Report Vision-Language Model "
            "(llama-mtmd-cli) and multimodal availability\",\"inputSchema\":{\"type\":\"object\",\"properties\":{}}},"
            "{\"name\":\"hcsuda_qlora_status\",\"description\":\"Report 4-bit/8-bit QLoRA and LoRA "
            "training support on Vulkan/CPU\",\"inputSchema\":{\"type\":\"object\",\"properties\":{}}}"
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
    bool inString = false;
    for (size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (inString) {
            if (c == '\\') {
                ++i;
            } else if (c == '"') {
                inString = false;
            }
        } else if (c == '"') {
            inString = true;
        } else if (c == '{' || c == '[') {
            if (++depth > 32) {
                return true;
            }
        } else if (c == '}' || c == ']') {
            --depth;
        }
    }
    return false;
}

/* Validate the JSON grammar before looking up request fields. The message-size and
 * nesting checks run first, so this pass requires no heap storage and bounded recursion. */
class JsonSyntax {
public:
    explicit JsonSyntax(std::string_view text) : text_(text) {}

    bool objectMessage()
    {
        skipSpace();
        if (peek() != '{' || !readValue()) {
            return false;
        }
        skipSpace();
        return pos_ == text_.size();
    }

private:
    char peek() const { return pos_ < text_.size() ? text_[pos_] : '\0'; }

    bool take(char expected)
    {
        if (peek() != expected) {
            return false;
        }
        ++pos_;
        return true;
    }

    void skipSpace()
    {
        while (peek() == ' ' || peek() == '\t' || peek() == '\r' || peek() == '\n') {
            ++pos_;
        }
    }

    bool readUtf8Tail(unsigned char first)
    {
        if (first < 0xc2 || first > 0xf4) {
            return false;
        }
        const unsigned tail = first < 0xe0 ? 1u : (first < 0xf0 ? 2u : 3u);
        unsigned codePoint = first & (0x7fu >> (tail + 1u));
        for (unsigned i = 0; i < tail; ++i) {
            const auto part = static_cast<unsigned char>(peek());
            if ((part & 0xc0u) != 0x80u) {
                return false;
            }
            codePoint = (codePoint << 6) | (part & 0x3fu);
            ++pos_;
        }
        constexpr unsigned minimum[] = {0, 0x80, 0x800, 0x10000};
        return codePoint >= minimum[tail] && codePoint <= 0x10ffffu &&
               (codePoint < 0xd800 || codePoint > 0xdfff);
    }

    bool readString()
    {
        if (!take('"')) {
            return false;
        }
        while (pos_ < text_.size()) {
            const auto c = static_cast<unsigned char>(text_[pos_++]);
            if (c == '"') {
                return true;
            }
            if (c < 0x20) {
                return false;
            }
            if (c >= 0x80 && !readUtf8Tail(c)) {
                return false;
            }
            if (c != '\\') {
                continue;
            }
            if (take('u')) {
                for (int digit = 0; digit < 4; ++digit) {
                    if (!std::isxdigit(static_cast<unsigned char>(peek()))) {
                        return false;
                    }
                    ++pos_;
                }
            } else {
                constexpr std::string_view escaped = R"("\/bfnrt)";
                if (escaped.find(peek()) == std::string_view::npos) {
                    return false;
                }
                ++pos_;
            }
        }
        return false;
    }

    bool readDigits()
    {
        const size_t start = pos_;
        while (peek() >= '0' && peek() <= '9') {
            ++pos_;
        }
        return pos_ > start;
    }

    bool readNumber()
    {
        take('-');
        if (!take('0') && !readDigits()) {
            return false;
        }
        if (take('.') && !readDigits()) {
            return false;
        }
        if (take('e') || take('E')) {
            if (!take('+')) {
                take('-');
            }
            return readDigits();
        }
        return true;
    }

    bool readLiteral(std::string_view token)
    {
        if (text_.substr(pos_, token.size()) != token) {
            return false;
        }
        pos_ += token.size();
        return true;
    }

    bool readContainer(char close, bool object)
    {
        ++pos_;
        skipSpace();
        if (take(close)) {
            return true;
        }
        do {
            skipSpace();
            if (object) {
                if (!readString()) {
                    return false;
                }
                skipSpace();
                if (!take(':')) {
                    return false;
                }
            }
            if (!readValue()) {
                return false;
            }
            skipSpace();
        } while (take(','));
        return take(close);
    }

    bool readValue()
    {
        skipSpace();
        switch (peek()) {
        case '{': return readContainer('}', true);
        case '[': return readContainer(']', false);
        case '"': return readString();
        case 't': return readLiteral("true");
        case 'f': return readLiteral("false");
        case 'n': return readLiteral("null");
        default: return readNumber();
        }
    }

    std::string_view text_;
    size_t pos_ = 0;
};

bool routingNameMatches(std::string_view header, const std::string& name)
{
    constexpr std::string_view prefix = "=?base64?";
    constexpr std::string_view alphabet =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    if (!header.starts_with(prefix) || !header.ends_with("?=")) {
        return header == name;
    }
    if (header.size() <= prefix.size() + 2) {
        return false;
    }
    header.remove_prefix(prefix.size());
    header.remove_suffix(2);
    if (header.size() % 4 != 0) {
        return false;
    }
    std::string decoded;
    for (size_t i = 0; i < header.size(); i += 4) {
        const auto group = header.substr(i, 4);
        const bool last = i + 4 == header.size();
        const size_t first = alphabet.find(group[0]);
        const size_t second = alphabet.find(group[1]);
        if (first == std::string_view::npos || second == std::string_view::npos) {
            return false;
        }
        decoded.push_back(static_cast<char>((first << 2) | (second >> 4)));
        if (group[2] == '=') {
            return last && group[3] == '=' && (second & 15u) == 0 && decoded == name;
        }
        const size_t third = alphabet.find(group[2]);
        if (third == std::string_view::npos) {
            return false;
        }
        decoded.push_back(static_cast<char>(((second & 15u) << 4) | (third >> 2)));
        if (group[3] == '=') {
            return last && (third & 3u) == 0 && decoded == name;
        }
        const size_t fourth = alphabet.find(group[3]);
        if (fourth == std::string_view::npos) {
            return false;
        }
        decoded.push_back(static_cast<char>(((third & 3u) << 6) | fourth));
    }
    return decoded == name;
}

std::string handleMessage(const std::string& line, bool experimentalModern,
                          const HttpRouting* routing, int& httpStatus)
{
    const auto requestError = [&httpStatus](const std::string& id, int code,
                                            const std::string& message) {
        httpStatus = code == -32601 ? 404 : 400;
        return errorReply(id, code, message);
    };
    if (line.empty() || line.size() > kMaxMessageBytes) {
        return requestError("null", -32600, "invalid request size");
    }
    if (tooDeep(line)) {
        return requestError("null", -32600, "JSON nesting exceeds the limit");
    }
    size_t first = 0;
    while (first < line.size() && std::isspace(static_cast<unsigned char>(line[first]))) {
        ++first;
    }
    if (first < line.size() && line[first] == '[') {
        return requestError("null", -32600, "JSON-RPC batch requests are not supported");
    }
    if (!JsonSyntax(line).objectMessage()) {
        return requestError("null", -32700, "parse error: message is not a JSON object");
    }
    if (stringAt(line, keyValueStart(line, "jsonrpc")) != "2.0") {
        return requestError("null", -32600,
                          "invalid JSON-RPC 2.0 request envelope (single object, version 2.0)");
    }
    const std::string method = stringAt(line, keyValueStart(line, "method"));
    const std::string id = idField(line);
    if (method.empty()) {
        return requestError(id, -32600, "missing method");
    }

    const auto params = objectAt(line, keyValueStart(line, "params"));
    bool modern = false;
    if (experimentalModern) {
        const auto meta = objectAt(params, keyValueStart(params, "_meta"));
        const size_t versionField = keyValueStart(meta, kVersionKey);
        const size_t capabilitiesField = keyValueStart(meta, kCapabilitiesKey);
        modern = routing || method == "server/discover" || versionField != std::string::npos ||
                 capabilitiesField != std::string::npos;
        if (modern) {
            const std::string version = stringAt(meta, versionField);
            if (routing) {
                if (routing->version.empty() || routing->method != method ||
                    (!version.empty() && routing->version != version)) {
                    return requestError(id, -32020, "MCP version or method header does not match");
                }
                const bool namesTool = method == "tools/call" || method == "prompts/get";
                const bool namesResource = method == "resources/read";
                if (namesTool || namesResource) {
                    const auto name = stringAt(params, keyValueStart(params, namesTool ? "name" : "uri"));
                    if (routing->name.empty() || !routingNameMatches(routing->name, name)) {
                        return requestError(id, -32020, "Mcp-Name header does not match");
                    }
                }
                if (id == "null") {
                    return requestError(id, -32600, "HTTP MCP expects a request with an ID");
                }
            }
            if (version.empty()) {
                return requestError(id, -32602, "modern request requires a protocol version");
            }
            if (version != kModernProtocolVersion) {
                httpStatus = 400;
                return "{\"jsonrpc\":\"2.0\",\"id\":" + id +
                       ",\"error\":{\"code\":-32022,\"message\":\"Unsupported protocol version\","
                       "\"data\":{\"supported\":" + supportedVersions(!routing) + "," +
                       quoted("requested", version) + "}}}";
            }
            if (objectAt(meta, capabilitiesField).empty()) {
                return requestError(id, -32602, "modern request requires client capabilities");
            }
            if (method == "server/discover") {
                return modernReply(id, "{\"supportedVersions\":" + supportedVersions(!routing) +
                                           ",\"capabilities\":{\"tools\":{}}}", true);
            }
        }
    }

    if (method == "initialize") {
        if (modern) {
            return requestError(id, -32601, "initialize is unavailable on the modern protocol");
        }
        return reply(id, "{\"protocolVersion\":\"" + std::string(kProtocolVersion) +
                             "\",\"capabilities\":{\"tools\":{}},\"serverInfo\":" +
                             serverInfo() + "}");
    }
    if (!routing && method == "notifications/initialized") {
        return {}; /* notifications have no reply, ever */
    }
    if (method == "tools/list") {
        return modern ? modernReply(id, toolsList(), true) : reply(id, toolsList());
    }
    if (method == "tools/call") {
        const size_t nameStart = keyValueStart(params, "name");
        if (nameStart >= params.size() || params[nameStart] != '"') {
            return requestError(id, -32602, "tools/call requires a string \"name\"");
        }
        const size_t argsStart = keyValueStart(params, "arguments");
        const auto arguments = objectAt(params, argsStart);
        if (argsStart != std::string::npos && arguments.empty()) {
            return requestError(id, -32602, "tools/call \"arguments\" must be an object");
        }
        const std::string name = stringAt(params, nameStart);
        std::string payload;
        if (name.empty()) {
            /* JSON-RPC 2.0: a structurally valid request with a missing required
             * parameter is -32602 (invalid params), not -32601 (method not found). */
            return requestError(id, -32602, "tools/call requires a non-empty \"name\" string");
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
            payload = inspectModelPayload(stringAt(arguments, keyValueStart(arguments, "model_id")));
        } else if (name == "hcsuda_probe_backends") {
            payload = hcs::inference::backendsToJson(hcs::inference::probeBackends());
        } else if (name == "hcsuda_image_autofit") {
            const auto fit = hcs::image::autoFitDimensions(1920, 1080, 1024, 16);
            payload = "{\"src\":[1920,1080],\"fit\":[" + std::to_string(fit.fit_width) + "," +
                      std::to_string(fit.fit_height) + "],\"align\":16}";
        } else if (name == "hcsuda_translate_cuda") {
            std::string src = stringAt(arguments, keyValueStart(arguments, "source"));
            if (src.empty()) {
                src = "__global__ void k(float* a, float* b, float* c, int n){ int i=blockIdx.x*blockDim.x+threadIdx.x; if(i<n) c[i]=a[i]+b[i]; }";
            }
            std::string hcsir;
            std::string report;
            const hcsResult r = hcs::cudatranslate::translate(src.data(), src.size(), &hcsir, &report);
            payload = (r == HCS_SUCCESS && !report.empty()) ? report : "{\"ok\":false,\"error\":\"unsupported CUDA construct\"}";
        } else if (name == "hcsuda_vlm_capabilities") {
            const auto b = hcs::inference::probeBackends();
            payload = "{\"has_mtmd\":" + std::string(b.has_mtmd ? "true" : "false") +
                      ",\"has_whisper\":" + std::string(b.has_whisper ? "true" : "false") +
                      ",\"has_python_onnx\":" + std::string(b.has_python_onnx ? "true" : "false") +
                      ",\"device\":\"" + escape(b.device_name) + "\"}";
        } else if (name == "hcsuda_qlora_status") {
            payload = "{\"qlora_4bit\":true,\"lora_f32_merge\":true,\"formats\":[\"Q4_0\",\"Q8_0\",\"F16\"]}";
        } else {
            return requestError(id, modern ? -32602 : -32601, "unknown tool: " + name);
        }
        const std::string result = "{\"content\":[{\"type\":\"text\",\"text\":\"" +
                                   escape(payload) + "\"}],\"isError\":false}";
        return modern ? modernReply(id, result) : reply(id, result);
    }
    if (!modern && method == "resources/list") {
        return reply(id, "{\"resources\":[]}");
    }
    if (!modern && method == "prompts/list") {
        return reply(id, "{\"prompts\":[]}");
    }
    return requestError(id, -32601, "method not found: " + method);
}

} // namespace

std::string handle(const std::string& line, bool experimentalModern)
{
    int unused = 0;
    return handleMessage(line, experimentalModern, nullptr, unused);
}

HttpReply handleHttp(const std::string& body, const HttpRouting& routing)
{
    HttpReply reply;
    reply.body = handleMessage(body, true, &routing, reply.status);
    return reply;
}

} // namespace hcs::mcp
