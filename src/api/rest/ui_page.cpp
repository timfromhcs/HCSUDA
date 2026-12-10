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

std::string canvasPage(const std::string& token)
{
    std::string out = R"CANVAS(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>HCSUDA Denoise Canvas</title>
<style>
:root{color-scheme:dark light;--accent:#00d4ff;--panel:rgba(0,0,0,.35)}
@media(prefers-color-scheme:light){:root{--panel:rgba(255,255,255,.6)}}
body{margin:0;padding:16px;font-family:system-ui,sans-serif;background:transparent}
.card{border:1px solid var(--border,rgba(128,128,128,.4));border-radius:12px;padding:16px;background:var(--panel)}
.badge{border:1px solid var(--accent);border-radius:999px;padding:2px 10px;font-size:12px}
pre{font-family:ui-monospace,monospace;font-size:14px;line-height:1.7;white-space:pre-wrap;min-height:4em}
button{border:1px solid var(--accent);background:transparent;color:inherit;border-radius:8px;padding:6px 14px;cursor:pointer}
button:focus-visible,input:focus-visible{outline:2px solid var(--accent);outline-offset:2px}
input[type=range]{accent-color:var(--accent);width:60%}
@media(prefers-reduced-motion:reduce){pre{filter:none}}
</style></head><body>
<section class="card" aria-label="dLLM denoise canvas">
<div><strong>Denoise canvas</strong> <span class="badge" id="badge">synthetic</span>
<span id="step" aria-live="polite">step 0 / 0</span></div>
<pre id="view" aria-live="polite"></pre>
<div><input id="scrub" type="range" min="0" max="0" value="0" aria-label="Denoising step">
<button id="replay" type="button">Replay</button><button id="end" type="button">Final</button></div>
<div id="status">Loading same-origin frames…</div>
</section>
<script>
(function(){var token='__HCS_TOKEN__',frames=[],i=0;
var view=document.getElementById('view'),scrub=document.getElementById('scrub'),
step=document.getElementById('step'),status=document.getElementById('status');
function render(){if(!frames.length){return}view.textContent=frames[i].snapshot||'';
scrub.value=String(i);step.textContent='step '+frames[i].step+' / '+(frames.length-1)}
function replay(){if(!frames.length){return}i=0;render();var t=setInterval(function(){i++;
if(i>=frames.length){i=frames.length-1;clearInterval(t)}render()},220)}
document.getElementById('replay').onclick=replay;
document.getElementById('end').onclick=function(){if(frames.length){i=frames.length-1;render()}};
scrub.oninput=function(){i=Math.max(0,Math.min(frames.length-1,Number(scrub.value)));render()};
fetch('/api/v1/dllm/frames',{headers:{Authorization:'Bearer '+token}})
.then(function(r){if(!r.ok){throw new Error('HTTP '+r.status)}return r.json()})
.then(function(d){frames=d.frames||[];scrub.max=String(Math.max(0,frames.length-1));
status.textContent=d.synthetic?'Synthetic fixture frames — not model output.':'Frames loaded.';render()})
.catch(function(e){status.textContent='Frame request failed: '+e.message})})();
</script></body></html>)CANVAS";
    replaceAll(out, "__HCS_TOKEN__", escapeScript(token));
    return out;
}

} // namespace hcs::rest
