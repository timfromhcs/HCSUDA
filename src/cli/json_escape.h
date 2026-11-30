#pragma once

/* ASCII-safe JSON string escaping for tool reports built from untrusted strings
 * (driver names, model metadata, kernel names). Header-only, no build changes. */

#include <string>

namespace hcs::cli {

inline std::string escapeJsonAscii(const std::string& text)
{
    static const char* kHex = "0123456789abcdef";
    std::string out;
    out.reserve(text.size());
    for (char raw : text) {
        const unsigned char c = static_cast<unsigned char>(raw);
        if (c == '"' || c == '\\') {
            out.push_back('\\');
            out.push_back(static_cast<char>(c));
        } else if (c < 0x20 || c >= 0x7f) {
            out += "\\u00";
            out.push_back(kHex[c >> 4]);
            out.push_back(kHex[c & 0x0f]);
        } else {
            out.push_back(static_cast<char>(c));
        }
    }
    return out;
}

} // namespace hcs::cli
