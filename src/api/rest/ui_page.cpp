#include "api/rest/ui_page.h"
#include "hcsuda/hcsuda_version.h"

#include <string>
#include <string_view>

extern const unsigned char hcs_studio_html[];
extern const unsigned int hcs_studio_html_len;
extern const unsigned char hcs_studio_css[];
extern const unsigned int hcs_studio_css_len;
extern const unsigned char hcs_studio_js[];
extern const unsigned int hcs_studio_js_len;

namespace hcs::rest {
namespace {

std::string escapeScript(const std::string& text)
{
    std::string out;
    out.reserve(text.size());
    for (char c : text) {
        if (c == '\\' || c == '\'' || c == '<') {
            out.push_back('\\');
        }
        out.push_back(c);
    }
    return out;
}

void replaceAll(std::string& target, std::string_view marker, std::string_view value)
{
    size_t pos = 0;
    while ((pos = target.find(marker, pos)) != std::string::npos) {
        target.replace(pos, marker.size(), value);
        pos += value.size();
    }
}

} // namespace

std::string uiPage(const std::string& token)
{
    std::string out(reinterpret_cast<const char*>(hcs_studio_html), hcs_studio_html_len);
    const std::string_view css(reinterpret_cast<const char*>(hcs_studio_css), hcs_studio_css_len);
    const std::string_view js(reinterpret_cast<const char*>(hcs_studio_js), hcs_studio_js_len);
    replaceAll(out, "/*{{STUDIO_CSS}}*/", css);
    replaceAll(out, "/*{{STUDIO_JS}}*/", js);
    replaceAll(out, "__HCS_VERSION__", HCS_VERSION_STRING);
    replaceAll(out, "__HCS_TOKEN__", escapeScript(token));
    return out;
}

} // namespace hcs::rest
