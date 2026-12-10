#include "translation/ptx_experimental/ptx_import.h"

#include "core/internal.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <map>
#include <sstream>
#include <vector>

namespace hcs::ptx {
namespace {

hcsResult unsupported(const std::string& detail)
{
    return fail(HCS_E_TRANSLATION_UNSUPPORTED, "hcsptx.import", detail);
}

std::string trim(const std::string& text)
{
    size_t begin = 0;
    size_t end = text.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(text[begin]))) ++begin;
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1]))) --end;
    return text.substr(begin, end - begin);
}

bool isRegister(const std::string& token)
{
    if (token.size() < 2 || token[0] != '%') return false;
    if (!std::isalnum(static_cast<unsigned char>(token[1]))) return false;
    /* Accept only plain %-register names. Anything else (a stray ';' from a doubled
     * terminator, '@', '.' in a special register, a literal, ...) must fail closed
     * instead of being silently treated as an input parameter. */
    for (size_t i = 1; i < token.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(token[i]);
        if (!std::isalnum(c) && c != '_') return false;
    }
    return true;
}

std::vector<std::string> tokens(const std::string& line)
{
    std::string copy = line;
    std::replace(copy.begin(), copy.end(), ',', ' ');
    if (!copy.empty() && copy.back() == ';') copy.pop_back();
    std::istringstream stream(copy);
    std::vector<std::string> result;
    std::string token;
    while (stream >> token) result.push_back(token);
    return result;
}

std::string escape(const std::string& text)
{
    std::string out;
    for (char c : text) {
        if (c == '"' || c == '\\') out.push_back('\\');
        out.push_back(c);
    }
    return out;
}

} // namespace

hcsResult importText(const char* text, size_t size, std::string* outHcsir,
                     std::string* outReport)
{
    if (!outHcsir) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "hcsptx.import", "output is required");
    }
    outHcsir->clear();
    if (!text || size == 0) return unsupported("empty PTX input");
    if (size > kMaxPtxBytes) {
        return hcs::fail(HCS_E_SECURITY_POLICY, "hcsptx.import", "PTX input exceeds 64 KiB");
    }
    for (size_t i = 0; i < size; ++i) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        if (c == 0 || c < 0x09 || (c > 0x0d && c < 0x20)) {
            return unsupported("binary or control character in PTX input");
        }
    }

    std::string version;
    std::string target;
    struct Instruction {
        std::string op;
        std::vector<std::string> args;
    };
    std::vector<Instruction> instructions;

    bool seenVersion = false;
    bool seenTarget = false;
    std::istringstream stream(std::string(text, size));
    std::string raw;
    while (std::getline(stream, raw)) {
        if (raw.size() > 256) return unsupported("PTX line exceeds 256 bytes");
        std::string line = trim(raw);
        if (line.empty() || line.rfind("//", 0) == 0) continue;
        if (line.rfind(".version", 0) == 0) {
            if (seenVersion) return unsupported("duplicate .version directive");
            seenVersion = true;
            const auto parts = tokens(line);
            if (parts.size() != 2) return unsupported("malformed .version directive");
            version = parts[1];
            continue;
        }
        if (line.rfind(".target", 0) == 0) {
            if (seenTarget) return unsupported("duplicate .target directive");
            seenTarget = true;
            const auto parts = tokens(line);
            if (parts.size() != 2) return unsupported("malformed .target directive");
            target = parts[1];
            continue;
        }
        if (line == "{" || line == "}" || line == "(" || line == ")" ||
            line.rfind(".visible", 0) == 0 ||
            line.rfind(".entry", 0) == 0) {
            continue; /* declarative kernel framing, not an instruction */
        }
        if (line[0] == '.') return unsupported("unsupported PTX directive: " + line);
        if (line.back() != ';') return unsupported("PTX instruction is missing a terminator");
        const auto parts = tokens(line);
        if (parts.empty()) continue;
        Instruction inst{parts[0], std::vector<std::string>(parts.begin() + 1, parts.end())};
        for (const auto& arg : inst.args) {
            if (!isRegister(arg)) return unsupported("only %-registers are supported");
        }
        instructions.push_back(inst);
        if (instructions.size() > 64) return unsupported("PTX instruction limit is 64");
    }

    if (version.empty()) return unsupported("missing .version directive");
    int major = 0;
    int minor = 0;
    char trailing = '\0';
    if (std::sscanf(version.c_str(), "%d.%d%c", &major, &minor, &trailing) != 2) {
        return unsupported("unsupported PTX version: " + version);
    }
    int maxMinor = -1;
    switch (major) {
        case 3: maxMinor = 2; break;
        case 4: maxMinor = 3; break;
        case 5: maxMinor = 0; break;
        case 6: maxMinor = 3; break;
        case 7: maxMinor = 8; break;
        case 8: maxMinor = 8; break;
        default: break;
    }
    if (minor < 0 || minor > maxMinor) {
        return unsupported("unsupported PTX version: " + version);
    }
    if (!target.empty() && target != "sm_61" && target != "sm_70" && target != "sm_75" &&
        target != "sm_80" && target != "sm_86" && target != "sm_90") {
        return unsupported("unsupported PTX target: " + target);
    }

    std::map<std::string, std::string> values;
    std::vector<std::string> params;
    auto resolve = [&](const std::string& reg) -> std::string {
        const auto found = values.find(reg);
        if (found != values.end()) return found->second;
        const std::string name = "p" + std::to_string(params.size());
        params.push_back(name);
        values[reg] = name;
        return name;
    };

    std::ostringstream hcsir;
    hcsir << "hcsir 1\nkernel ptx_import\n";
    size_t valueCount = 0;
    size_t opCount = 0;
    for (const auto& inst : instructions) {
        const std::string& op = inst.op;
        std::string mapped;
        if (op == "add.f32" || op == "sub.f32" || op == "mul.f32" ||
            op == "min.f32" || op == "max.f32") {
            if (inst.args.size() != 3) return unsupported("wrong operand count for " + op);
            mapped = op.substr(0, op.find('.'));
        } else if (op == "div.approx.f32") {
            if (inst.args.size() != 3) return unsupported("wrong operand count for div.approx.f32");
            mapped = "div";
        } else if (op == "fma.rn.f32") {
            if (inst.args.size() != 4) return unsupported("wrong operand count for fma.rn.f32");
            mapped = "fma";
        } else if (op == "mov.f32") {
            if (inst.args.size() != 2) return unsupported("wrong operand count for mov.f32");
            mapped = "mov";
        } else {
            return unsupported("unsupported PTX opcode: " + op);
        }
        const std::string dst = "v" + std::to_string(valueCount++);
        if (mapped == "mov") {
            /* PTX mov.f32 is a bit copy. `add x, zero` is not equivalent for -0.0
             * (-0.0 + 0.0 == +0.0) so the value is aliased instead of recomputed. */
            values[inst.args[0]] = resolve(inst.args[1]);
            --valueCount;
            continue;
        }
        if (mapped == "fma") {
            hcsir << "  " << dst << " = fma " << resolve(inst.args[1]) << ", "
                  << resolve(inst.args[2]) << ", " << resolve(inst.args[3]) << '\n';
        } else {
            hcsir << "  " << dst << " = " << mapped << ' ' << resolve(inst.args[1]) << ", "
                  << resolve(inst.args[2]) << '\n';
        }
        values[inst.args[0]] = dst;
        ++opCount;
    }
    if (instructions.empty()) return unsupported("PTX contains no supported instructions");

    /* Prepend declarations now that all input registers are known. */
    std::ostringstream result;
    result << "hcsir 1\nkernel ptx_import\n";
    for (const auto& name : params) result << "param " << name << " : f32\n";
    result << "const zero : f32 = 0.0\nlocal_size 64\n\nentry:\n";
    result << hcsir.str().substr(std::string("hcsir 1\nkernel ptx_import\n").size());
    result << "  ret\n";
    *outHcsir = result.str();

    if (outReport) {
        *outReport = "{\"importer\":\"hcsptx/1\",\"version\":\"" + escape(version) +
                     "\",\"target\":\"" + escape(target) + "\",\"operations\":" +
                     std::to_string(opCount) +
                     ",\"note\":\"experimental scalar FP32 subset; no CUBIN/SASS execution\"}";
    }
    return HCS_SUCCESS;
}

} // namespace hcs::ptx
