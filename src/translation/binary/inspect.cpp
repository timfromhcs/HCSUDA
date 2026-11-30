#include "translation/binary/inspect.h"
#include "core/internal.h"

#include <cctype>
#include <cstdlib>
#include <cstring>

namespace hcs::cudabinary {
namespace {

constexpr uint32_t kFatbinMagic = 0x45574849u; /* CUDA fatbin container magic */
constexpr size_t kMaxInspectBytes = 64u << 20;  /* 64 MiB hard cap */

uint32_t readU32(const unsigned char* p)
{
    return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) | (static_cast<uint32_t>(p[3]) << 24);
}

std::string takeToken(const unsigned char* begin, const unsigned char* end, const char* prefix)
{
    const size_t n = std::strlen(prefix);
    if (static_cast<size_t>(end - begin) < n) return {};
    for (size_t i = 0; i < n; ++i) {
        if (std::tolower(static_cast<unsigned char>(begin[i])) !=
            static_cast<unsigned char>(prefix[i])) {
            return {};
        }
    }
    size_t j = n;
    while (j < static_cast<size_t>(end - begin) && begin[j] != 0 &&
           !std::isspace(begin[j]) && begin[j] != ';' && begin[j] != '\r' && begin[j] != '\n') {
        ++j;
    }
    return std::string(reinterpret_cast<const char*>(begin + n), j - n);
}

std::string escape(const std::string& text)
{
    static const char* kHex = "0123456789abcdef";
    std::string out;
    for (char raw : text) {
        const unsigned char c = static_cast<unsigned char>(raw);
        if (c == '"' || c == '\\') {
            out.push_back('\\');
            out.push_back(static_cast<char>(c));
        } else if (c < 0x20 || c >= 0x7f) {
            /* Report fields come from untrusted binary input. Emitting raw control
             * bytes (or non-ASCII bytes) would produce invalid JSON. */
            out += "\\u00";
            out.push_back(kHex[c >> 4]);
            out.push_back(kHex[c & 0x0f]);
        } else {
            out.push_back(static_cast<char>(c));
        }
    }
    return out;
}

/* Bounded scan for the first sm_<digits> token; purely descriptive, never used for dispatch. */
std::string findSmTarget(const unsigned char* bytes, size_t size)
{
    for (size_t i = 0; i + 3 <= size; ++i) {
        if (bytes[i] != 's' || bytes[i + 1] != 'm' || bytes[i + 2] != '_') continue;
        size_t end = i + 3;
        while (end < size && end - i < 10 && std::isdigit(bytes[end])) ++end;
        if (end > i + 3) {
            return std::string(reinterpret_cast<const char*>(bytes + i), end - i);
        }
    }
    return {};
}

uint16_t readU16(const unsigned char* p)
{
    return static_cast<uint16_t>(static_cast<uint16_t>(p[0]) |
                                 (static_cast<uint16_t>(p[1]) << 8));
}

/* Bounded metadata-only scan of a fatbin container. No payload is extracted, decoded or run. */
void countEmbedded(const unsigned char* bytes, size_t size, Report* out)
{
    constexpr uint32_t kMaxPayloads = 32;
    const auto* end = bytes + size;
    for (size_t i = 0; i + 4 <= size; ++i) {
        if (bytes[i] == 0x7F && bytes[i + 1] == 'E' && bytes[i + 2] == 'L' &&
            bytes[i + 3] == 'F' && out->embeddedElf < kMaxPayloads) {
            ++out->embeddedElf;
        }
    }
    for (size_t i = 0; i + 8 <= size; ++i) {
        const char* text = reinterpret_cast<const char*>(bytes + i);
        if (std::strncmp(text, ".version", 8) == 0) {
            if (out->embeddedPtx < kMaxPayloads) ++out->embeddedPtx;
            if (out->ptxVersion == 0) {
                const auto version = takeToken(bytes + i + 8, end, " ");
                if (!version.empty()) {
                    out->ptxVersion = static_cast<uint32_t>(std::atoi(version.c_str()));
                }
            }
        }
        if (out->target.empty() && std::strncmp(text, ".target", 7) == 0) {
            out->target = takeToken(bytes + i + 7, end, " ");
        }
    }
}

} // namespace

const char* kindName(Kind kind)
{
    switch (kind) {
    case Kind::ElfCubin: return "elf_cubin";
    case Kind::Fatbin: return "fatbin";
    case Kind::PtxText: return "ptx_text";
    case Kind::Unknown: return "unknown";
    }
    return "unknown";
}

hcsResult inspect(const void* data, size_t size, Report* out)
{
    if (!out) return hcs::fail(HCS_E_INVALID_ARGUMENT, "cubinspect", "output report is null");
    if (!data || size == 0) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "cubinspect", "input buffer is empty");
    }
    if (size > kMaxInspectBytes) {
        return hcs::fail(HCS_E_SECURITY_POLICY, "cubinspect", "input exceeds 64 MiB limit");
    }
    const auto* bytes = static_cast<const unsigned char*>(data);
    *out = Report{};
    out->executable = false;

    if (size >= 4 && bytes[0] == 0x7F && bytes[1] == 'E' && bytes[2] == 'L' && bytes[3] == 'F') {
        out->kind = Kind::ElfCubin;
        if (size > 4) out->elfClass = bytes[4];
        if (size >= 20) out->elfMachine = readU16(bytes + 18);
        out->smTarget = findSmTarget(bytes, size);
        out->reason = "NVIDIA CUBIN/SASS ELF detected; execution on AMD hardware is unsupported";
        return HCS_SUCCESS;
    }
    if (size >= 8 && readU32(bytes) == kFatbinMagic) {
        out->kind = Kind::Fatbin;
        countEmbedded(bytes, size, out);
        if (out->smTarget.empty()) out->smTarget = findSmTarget(bytes, size);
        out->reason = "CUDA fatbin container detected; embedded CUBIN is unsupported, textual PTX "
                      "can only be migrated by the experimental source path";
        return HCS_SUCCESS;
    }

    /* Textual PTX detection with bounded scanning of the first 4 KiB. */
    const size_t head = size < 4096 ? size : 4096;
    const auto* end = bytes + head;
    size_t versionOffset = head;
    size_t targetOffset = head;
    for (size_t i = 0; i + 8 <= head; ++i) {
        if (versionOffset == head &&
            std::strncmp(reinterpret_cast<const char*>(bytes + i), ".version", 8) == 0) {
            versionOffset = i + 8;
        }
        if (targetOffset == head &&
            std::strncmp(reinterpret_cast<const char*>(bytes + i), ".target", 7) == 0) {
            targetOffset = i;
        }
    }
    if (versionOffset != head) {
        out->kind = Kind::PtxText;
        const auto version = takeToken(bytes + versionOffset, end, " ");
        if (!version.empty()) out->ptxVersion = static_cast<uint32_t>(std::atoi(version.c_str()));
        if (targetOffset != head) out->target = takeToken(bytes + targetOffset + 7, end, " ");
        out->reason = "textual PTX detected; V1 importer is experimental/absent and CUBIN "
                      "execution on AMD is unsupported";
        return HCS_SUCCESS;
    }

    out->kind = Kind::Unknown;
    out->reason = "no recognized CUDA binary or PTX header; migration not attempted";
    return HCS_SUCCESS;
}

std::string toJson(const Report& report)
{
    std::string json = "{\"kind\":\"" + std::string(kindName(report.kind)) + "\",\"ptx_version\":" +
                       std::to_string(report.ptxVersion) + ",\"target\":\"" + escape(report.target) +
                       "\",\"executable\":" + (report.executable ? "true" : "false") +
                       ",\"embedded_elf\":" + std::to_string(report.embeddedElf) +
                       ",\"embedded_ptx\":" + std::to_string(report.embeddedPtx) +
                       ",\"elf_class\":" + std::to_string(report.elfClass) +
                       ",\"elf_machine\":" + std::to_string(report.elfMachine) +
                       ",\"sm_target\":\"" + escape(report.smTarget) + "\","
                       "\"reason\":\"" + escape(report.reason) + "\"}";
    return json;
}

} // namespace hcs::cudabinary
