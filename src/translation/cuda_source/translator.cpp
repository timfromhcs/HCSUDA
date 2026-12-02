#include "translation/cuda_source/translator.h"

#include "core/internal.h"
#include "translation/cuda_source/scanner.h"

#include <algorithm>
#include <cctype>
#include <cstring>

namespace hcs::cudatranslate {
namespace {

std::string stripComments(const std::string& source)
{
    std::string out;
    out.reserve(source.size());
    bool lineComment = false;
    bool blockComment = false;
    for (size_t i = 0; i < source.size(); ++i) {
        const char c = source[i];
        if (lineComment) {
            if (c == '\n') {
                lineComment = false;
                out.push_back(c);
            }
            continue;
        }
        if (blockComment) {
            if (c == '*' && i + 1 < source.size() && source[i + 1] == '/') {
                blockComment = false;
                ++i;
            }
            continue;
        }
        if (c == '/' && i + 1 < source.size() && source[i + 1] == '/') {
            lineComment = true;
            ++i;
            continue;
        }
        if (c == '/' && i + 1 < source.size() && source[i + 1] == '*') {
            blockComment = true;
            ++i;
            continue;
        }
        out.push_back(c);
    }
    return out;
}

std::string noSpaces(const std::string& text)
{
    std::string out;
    for (char c : text) {
        if (!std::isspace(static_cast<unsigned char>(c))) {
            out.push_back(c);
        }
    }
    return out;
}

hcsResult unsupported(const std::string& detail)
{
    return fail(HCS_E_TRANSLATION_UNSUPPORTED, "hcsport.convert", detail);
}

void replaceAll(std::string* text, const std::string& from, const std::string& to)
{
    if (from.empty()) return;
    size_t pos = 0;
    while ((pos = text->find(from, pos)) != std::string::npos) {
        text->replace(pos, from.size(), to);
        pos += to.size();
    }
}

std::string lastIdentifier(const std::string& text)
{
    size_t end = text.size();
    while (end > 0 && !(std::isalnum(static_cast<unsigned char>(text[end - 1])) ||
                        text[end - 1] == '_')) {
        --end;
    }
    size_t start = end;
    while (start > 0 && (std::isalnum(static_cast<unsigned char>(text[start - 1])) ||
                         text[start - 1] == '_')) {
        --start;
    }
    return text.substr(start, end - start);
}

bool extractBlock(const std::string& source, size_t begin, std::string* signature,
                  std::string* body)
{
    const size_t openParen = source.find('(', begin);
    if (openParen == std::string::npos || openParen - begin > 128) {
        return false;
    }
    int depth = 0;
    size_t closeParen = std::string::npos;
    for (size_t i = openParen; i < source.size(); ++i) {
        if (source[i] == '(') {
            ++depth;
        } else if (source[i] == ')') {
            if (--depth == 0) {
                closeParen = i;
                break;
            }
        }
    }
    if (closeParen == std::string::npos) {
        return false;
    }
    const size_t openBrace = source.find('{', closeParen);
    if (openBrace == std::string::npos || openBrace - closeParen > 64) {
        return false;
    }
    depth = 0;
    size_t closeBrace = std::string::npos;
    for (size_t i = openBrace; i < source.size(); ++i) {
        if (source[i] == '{') {
            ++depth;
        } else if (source[i] == '}') {
            if (--depth == 0) {
                closeBrace = i;
                break;
            }
        }
    }
    if (closeBrace == std::string::npos || closeBrace - openBrace > kMaxKernelBytes) {
        return false;
    }
    *signature = source.substr(begin, closeParen - begin + 1);
    *body = source.substr(openBrace + 1, closeBrace - openBrace - 1);
    return true;
}

} // namespace

hcsResult translate(const char* source, size_t size, std::string* outHcsir,
                    std::string* outReportJson)
{
    if (!source || !outHcsir) {
        return fail(HCS_E_INVALID_ARGUMENT, "hcsport.convert", "source and output are required");
    }
    if (size == 0 || size > 4u << 20) {
        return fail(HCS_E_SECURITY_POLICY, "hcsport.convert", "source size is out of range");
    }
    const std::string clean = stripComments(std::string(source, size));
    const std::string compactSource = noSpaces(clean);
    static const char* blockedSource[] = {"__device__", "template<", "__constant__"};
    for (const char* token : blockedSource) {
        if (compactSource.find(token) != std::string::npos) {
            return unsupported(std::string("unsupported construct outside kernel: ") + token);
        }
    }
    const size_t global = clean.find("__global__");
    if (global == std::string::npos) {
        return unsupported("no __global__ kernel found");
    }
    const size_t voidPos = clean.find("void", global + 10);
    if (voidPos == std::string::npos || voidPos - global > 64) {
        return unsupported("only '__global__ void <name>(...)' kernels are supported");
    }
    size_t nameStart = voidPos + 4;
    while (nameStart < clean.size() && std::isspace(static_cast<unsigned char>(clean[nameStart]))) {
        ++nameStart;
    }
    size_t nameEnd = nameStart;
    while (nameEnd < clean.size() &&
           (std::isalnum(static_cast<unsigned char>(clean[nameEnd])) || clean[nameEnd] == '_')) {
        ++nameEnd;
    }
    if (nameEnd == nameStart) {
        return unsupported("kernel name is missing");
    }
    std::string kernelName = clean.substr(nameStart, nameEnd - nameStart);

    std::string signature;
    std::string body;
    if (!extractBlock(clean, nameEnd, &signature, &body)) {
        return unsupported("kernel signature or body could not be parsed");
    }

    const size_t paramsOpen = signature.find('(');
    std::string params = paramsOpen == std::string::npos
                             ? std::string()
                             : signature.substr(paramsOpen + 1);
    params.erase(std::remove(params.begin(), params.end(), ')'), params.end());
    std::vector<std::string> pointerNames;
    std::string alphaName;
    std::string betaName;
    std::string countName;
    std::vector<std::string> intNames;
    size_t start = 0;
    while (start <= params.size()) {
        const size_t comma = params.find(',', start);
        const std::string part = params.substr(start, comma == std::string::npos
                                                         ? std::string::npos
                                                         : comma - start);
        const std::string compact = noSpaces(part);
        if (!compact.empty()) {
            const size_t star = compact.rfind('*');
            const std::string identifier = lastIdentifier(compact);
            if (star != std::string::npos && !identifier.empty()) {
                if (compact.find("float") == std::string::npos) {
                    return unsupported("only float* storage buffers are supported");
                }
                pointerNames.push_back(identifier);
            } else if (compact.find("float") == 0 && compact.size() > 5) {
                if (alphaName.empty()) {
                    alphaName = compact.substr(5); /* "floatalpha" -> "alpha" */
                } else {
                    betaName = compact.substr(5); /* "floatbeta" -> "beta" */
                }
            } else if (!identifier.empty()) {
                const std::string intName = compact.find("int") == 0      ? compact.substr(3)
                                : compact.find("size_t") == 0 ? compact.substr(6)
                                                              : identifier;
                intNames.push_back(intName);
                countName = intName;
            }
        }
        if (comma == std::string::npos) {
            break;
        }
        start = comma + 1;
    }
    if (countName.empty()) {
        return unsupported("expected one integer element-count parameter");
    }
    {
        /* Duplicate names would emit two HCSIR buffers with the same identifier, so
         * loads/stores would silently bind to the wrong one. Fail closed instead. */
        std::vector<std::string> allNames = pointerNames;
        if (!alphaName.empty()) allNames.push_back(alphaName);
        if (!betaName.empty()) allNames.push_back(betaName);
        for (const auto& name : intNames) allNames.push_back(name);
        for (size_t i = 0; i < allNames.size(); ++i) {
            for (size_t j = i + 1; j < allNames.size(); ++j) {
                if (allNames[i] == allNames[j]) {
                    return unsupported("duplicate parameter name: " + allNames[i]);
                }
            }
        }
    }

    std::string flat = noSpaces(body);
    static const char* blocked[] = {"atomic", "cuda", "__shared__", "cublas", "cudnn",
                                    "__syncthreads", "while", "for(", "malloc", "new"};
    for (const char* token : blocked) {
        if (flat.find(token) != std::string::npos) {
            return unsupported(std::string("unsupported construct in kernel body: ") + token);
        }
    }
    const bool twoD = flat.find("row=blockIdx.y*blockDim.y+threadIdx.y") != std::string::npos &&
                      flat.find("col=blockIdx.x*blockDim.x+threadIdx.x") != std::string::npos;
    std::string rowsName;
    std::string colsName;
    if (twoD) {
        if (intNames.size() < 2) {
            return unsupported("row-major 2-D kernels need separate rows and cols parameters");
        }
        /* Names must come from the expression and guard, not from parameter order: a
         * signature ending in `int cols, int rows` is still a valid row-major kernel. */
        const size_t index = flat.find("i=row*");
        if (index != std::string::npos) {
            const size_t plus = flat.find("+col", index + 6);
            if (plus != std::string::npos) {
                colsName = flat.substr(index + 6, plus - index - 6);
            }
        }
        if (colsName.empty() ||
            std::find(intNames.begin(), intNames.end(), colsName) == intNames.end()) {
            return unsupported("row-major 2-D kernels must define i = row * cols + col");
        }
        const size_t rowGuard = flat.find("if(row<");
        if (rowGuard != std::string::npos) {
            size_t end = rowGuard + 7;
            while (end < flat.size() && (std::isalnum(static_cast<unsigned char>(flat[end])) ||
                                         flat[end] == '_')) {
                ++end;
            }
            rowsName = flat.substr(rowGuard + 7, end - rowGuard - 7);
        }
        if (rowsName.empty()) {
            /* `if (col < cols && row < rows)` is equally valid; derive rows from the
             * remaining integer parameter and let the guard check below verify it. */
            const size_t colGuard = flat.find("if(col<");
            if (colGuard != std::string::npos) {
                size_t end = colGuard + 7;
                while (end < flat.size() && (std::isalnum(static_cast<unsigned char>(flat[end])) ||
                                             flat[end] == '_')) {
                    ++end;
                }
                if (flat.substr(colGuard + 7, end - colGuard - 7) != colsName) {
                    return unsupported("row-major 2-D kernels must define i = row * cols + col");
                }
                for (const auto& name : intNames) {
                    if (name != colsName) {
                        rowsName = name;
                        break;
                    }
                }
            }
        }
        if (rowsName.empty() ||
            std::find(intNames.begin(), intNames.end(), rowsName) == intNames.end() ||
            rowsName == colsName) {
            return unsupported("row-major 2-D kernels need separate rows and cols parameters");
        }
    } else if (flat.find("blockIdx.x*blockDim.x+threadIdx.x") == std::string::npos) {
        return unsupported("only canonical 1-D or row-major 2-D index expressions are supported");
    }

    /* Any controlling condition other than the documented bounds guard is rejected. The
     * lowering does not translate conditions, so `if (0) { ... }` or `if (i < n && false)`
     * would otherwise become an unconditional kernel that computes something the source
     * never runs. Guards are documented as untranslated (docs/api/hcsport.md), which is
     * only honest if a guard that changes semantics fails closed instead of being dropped. */
    {
        size_t scan = 0;
        while ((scan = flat.find("if(", scan)) != std::string::npos) {
            const size_t close = flat.find(')', scan);
            if (close == std::string::npos) {
                return unsupported("malformed condition in kernel body");
            }
            const std::string condition = flat.substr(scan + 3, close - scan - 3);
            const bool boundsGuard =
                twoD ? (condition == ("row<" + rowsName + "&&col<" + colsName) ||
                        condition == ("col<" + colsName + "&&row<" + rowsName))
                     : (condition == "i<" + countName);
            if (!boundsGuard) {
                return unsupported("unsupported kernel condition: if(" + condition + ")");
            }
            scan = close + 1;
        }
    }
    if (twoD) {
        replaceAll(&flat, "row*" + colsName + "+col", "i");
    }

    /* Identify the destination buffer, then match exactly one supported statement. */
    std::string outName;
    for (const auto& name : pointerNames) {
        if (flat.find(name + "[i]=") != std::string::npos) {
            outName = name;
            break;
        }
    }
    if (outName.empty()) {
        return unsupported("kernel body does not write to a float* buffer");
    }
    std::vector<std::string> inputs;
    for (const auto& name : pointerNames) {
        if (name != outName) inputs.push_back(name);
    }
    const std::string lhs = inputs.empty() ? std::string() : inputs[0];
    const std::string rhs = inputs.size() >= 2 ? inputs[1] : std::string();
    const std::string assign = outName + "[i]=";

    enum class Op {
        Unknown, Add, Sub, Mul, Div, Min, Max, Fma, Scale, Axpby,
        ScalarAdd, ScalarSub, ScalarMul, ScalarDiv
    };
    Op op = Op::Unknown;
    const char* opName = "unknown";
    if (!alphaName.empty() && !betaName.empty() && !lhs.empty() && !rhs.empty() &&
        flat.find(assign + alphaName + "*" + lhs + "[i]+" + betaName + "*" + rhs + "[i];") !=
            std::string::npos) {
        op = Op::Axpby;
        opName = "axpby";
    } else if (!alphaName.empty() && !lhs.empty() && rhs.empty() &&
        flat.find(assign + alphaName + "*" + lhs + "[i];") != std::string::npos) {
        op = Op::Scale;
        opName = "vecscale";
    } else if (!alphaName.empty() && !lhs.empty() && rhs.empty() &&
               flat.find(assign + lhs + "[i]+" + alphaName + ";") != std::string::npos) {
        op = Op::ScalarAdd;
        opName = "vecadd_scalar";
    } else if (!alphaName.empty() && !lhs.empty() && rhs.empty() &&
               flat.find(assign + alphaName + "+" + lhs + "[i];") != std::string::npos) {
        op = Op::ScalarAdd;
        opName = "vecadd_scalar";
    } else if (!alphaName.empty() && !lhs.empty() && rhs.empty() &&
               flat.find(assign + lhs + "[i]-" + alphaName + ";") != std::string::npos) {
        op = Op::ScalarSub;
        opName = "vecsub_scalar";
    } else if (!alphaName.empty() && !lhs.empty() && rhs.empty() &&
               flat.find(assign + lhs + "[i]*" + alphaName + ";") != std::string::npos) {
        op = Op::ScalarMul;
        opName = "vecmul_scalar";
    } else if (!alphaName.empty() && !lhs.empty() && rhs.empty() &&
               flat.find(assign + lhs + "[i]/" + alphaName + ";") != std::string::npos) {
        op = Op::ScalarDiv;
        opName = "vecdiv_scalar";
    } else if (!alphaName.empty() && !lhs.empty() && !rhs.empty() &&
               flat.find(assign + alphaName + "*" + rhs + "[i]+" + lhs + "[i];") !=
                   std::string::npos) {
        op = Op::Fma;
        opName = "fma";
    } else if (!lhs.empty() && !rhs.empty() &&
               flat.find(assign + lhs + "[i]+" + rhs + "[i];") != std::string::npos) {
        op = Op::Add;
        opName = "vecadd";
    } else if (!lhs.empty() && !rhs.empty() &&
               flat.find(assign + lhs + "[i]-" + rhs + "[i];") != std::string::npos) {
        op = Op::Sub;
        opName = "vecsub";
    } else if (!lhs.empty() && !rhs.empty() &&
               flat.find(assign + lhs + "[i]*" + rhs + "[i];") != std::string::npos) {
        op = Op::Mul;
        opName = "vecmul";
    } else if (!lhs.empty() && !rhs.empty() &&
               flat.find(assign + lhs + "[i]/" + rhs + "[i];") != std::string::npos) {
        op = Op::Div;
        opName = "vecdiv";
    } else if (!lhs.empty() && !rhs.empty() &&
               flat.find(assign + "min(" + lhs + "[i]," + rhs + "[i]);") != std::string::npos) {
        op = Op::Min;
        opName = "vecmin";
    } else if (!lhs.empty() && !rhs.empty() &&
               flat.find(assign + "max(" + lhs + "[i]," + rhs + "[i]);") != std::string::npos) {
        op = Op::Max;
        opName = "vecmax";
    }
    if (op == Op::Unknown) {
        return unsupported("kernel body is not a supported elementwise or scalar-broadcast "
                           "statement");
    }

    /* Fail closed on silent semantic drift: the matched assignment must be the only
     * buffer write and the body may not contain extra statements. Previously a second
     * statement such as `d[i] = a[i] * b[i];` was silently dropped from the output. */
    size_t writes = 0;
    for (const auto& name : pointerNames) {
        const std::string write = name + "[i]=";
        size_t position = 0;
        while ((position = flat.find(write, position)) != std::string::npos) {
            ++writes;
            position += write.size();
        }
    }
    if (writes != 1) {
        return unsupported("kernel body must contain exactly one buffer write");
    }
    const size_t statementBegin = flat.find(assign);
    const size_t statementEnd = statementBegin == std::string::npos
                                    ? std::string::npos
                                    : flat.find(';', statementBegin);
    if (statementEnd == std::string::npos) {
        return unsupported("supported assignment is not terminated");
    }
    const std::string suffix = flat.substr(statementEnd + 1);
    if (suffix.size() > 2) {
        return unsupported("trailing tokens after supported assignment");
    }
    for (char c : suffix) {
        if (c != '}' && c != ';') {
            return unsupported("trailing tokens after supported assignment");
        }
    }
    const size_t allowedSemicolons = twoD ? 4 : 2;
    if (static_cast<size_t>(std::count(flat.begin(), flat.end(), ';')) > allowedSemicolons) {
        return unsupported("extra statements in kernel body");
    }

    const bool scalarOp = op == Op::Scale || op == Op::ScalarAdd || op == Op::ScalarSub ||
                          op == Op::ScalarMul || op == Op::ScalarDiv;
    const size_t expectedPointers = scalarOp ? 2 : 3;
    if (pointerNames.size() != expectedPointers) {
        return unsupported(std::string("expected ") + std::to_string(expectedPointers) +
                           " float* buffers for " + opName);
    }

    std::string hcsir = "hcsir 1\nkernel " + kernelName + "\n";
    hcsir += "buffer 0 " + pointerNames[0] + " : f32\n";
    hcsir += "buffer 1 " + pointerNames[1] + " : f32\n";
    if (!scalarOp) {
        hcsir += "buffer 2 " + pointerNames[2] + " : f32\n";
    }
    hcsir += alphaName.empty() ? "const alpha : f32 = 1.0\n"
                               : "param " + alphaName + " : f32\n";
    if (!betaName.empty()) {
        hcsir += "param " + betaName + " : f32\n";
    }
    hcsir += "local_size 64\n\nentry:\n";
    hcsir += "  i = invocation\n";
    hcsir += "  va = load " + pointerNames[0] + ", i\n";
    if (!scalarOp) {
        hcsir += "  vb = load " + pointerNames[1] + ", i\n";
    }
    switch (op) {
    case Op::Add: hcsir += "  sum = add va, vb\n"; break;
    case Op::Sub: hcsir += "  sum = sub va, vb\n"; break;
    case Op::Mul: hcsir += "  sum = mul va, vb\n"; break;
    case Op::Div: hcsir += "  sum = div va, vb\n"; break;
    case Op::Min: hcsir += "  sum = min va, vb\n"; break;
    case Op::Max: hcsir += "  sum = max va, vb\n"; break;
    case Op::Fma: hcsir += "  sum = fma " + alphaName + ", vb, va\n"; break;
    case Op::Scale: hcsir += "  sum = mul " + alphaName + ", va\n"; break;
    case Op::ScalarAdd: hcsir += "  sum = add va, " + alphaName + "\n"; break;
    case Op::ScalarSub: hcsir += "  sum = sub va, " + alphaName + "\n"; break;
    case Op::ScalarMul: hcsir += "  sum = mul va, " + alphaName + "\n"; break;
    case Op::ScalarDiv: hcsir += "  sum = div va, " + alphaName + "\n"; break;
    case Op::Axpby:
        hcsir += "  ta = mul " + alphaName + ", va\n";
        hcsir += "  tb = mul " + betaName + ", vb\n";
        hcsir += "  sum = add ta, tb\n";
        break;
    case Op::Unknown: break;
    }
    hcsir += "  store " + outName + ", i, sum\n";
    hcsir += "  ret\n";
    *outHcsir = hcsir;

    if (outReportJson) {
        cudascan::Report scan;
        const hcsResult scanResult = cudascan::scan(source, size, &scan);
        std::string json = "{\"translator\":\"hcsport/1\",\"translated\":1,";
        json += "\"translated_construct\":\"" + kernelName + "\",";
        json += "\"operation\":\"" + std::string(opName) + "\",";
        json += std::string("\"index_model\":\"") + (twoD ? "2d_row_major" : "1d_flat") + "\",";
        json += "\"host_manual\":" +
                std::to_string(scanResult == HCS_SUCCESS ? scan.manualCount : 0) + ",";
        json += "\"host_unsupported\":" +
                std::to_string(scanResult == HCS_SUCCESS ? scan.unsupportedCount : 0) +
                ",\"note\":\"manual review required for host code and for the i<n guard; "
                "dispatch group count must be ceil(n/64)\"}";
        *outReportJson = json;
    }
    return HCS_SUCCESS;
}

} // namespace hcs::cudatranslate
