#include "inference/runtime/inference_runtime.h"

#include "inference/gguf_adapter/gguf_adapter.h"

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace hcs::inference {

std::string quoteProcessArgument(const std::string& arg)
{
    std::string out = "\"";
    size_t backslashes = 0;
    for (char c : arg) {
        if (c == '\\') {
            ++backslashes;
            continue;
        }
        if (c == '"') {
            out.append(backslashes * 2 + 1, '\\');
            out.push_back('"');
        } else {
            out.append(backslashes, '\\');
            out.push_back(c);
        }
        backslashes = 0;
    }
    out.append(backslashes * 2, '\\');
    out.push_back('"');
    return out;
}

namespace {

std::filesystem::path findTool(const char* env_name, const std::vector<std::filesystem::path>& candidates)
{
    if (const char* env_val = std::getenv(env_name)) {
        if (*env_val) {
            std::filesystem::path p(env_val);
            if (std::filesystem::is_regular_file(p)) return p;
        }
    }
    for (const auto& c : candidates) {
        std::error_code ec;
        if (!c.empty() && std::filesystem::is_regular_file(c, ec)) {
            return c;
        }
    }
    return {};
}

std::string quoteArg(const std::string& s)
{
    return quoteProcessArgument(s);
}

std::string absPathStr(const std::filesystem::path& p)
{
    if (p.empty()) return {};
    std::error_code ec;
    const auto abs = std::filesystem::absolute(p, ec);
    return ec ? p.string() : abs.string();
}

ExecResult runProcess(const std::string& cmd, const std::filesystem::path& working_dir = {})
{
    ExecResult res;
    res.command = cmd;
    const auto t0 = std::chrono::steady_clock::now();

#ifdef _WIN32
    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE outRead = nullptr, outWrite = nullptr;
    if (!CreatePipe(&outRead, &outWrite, &sa, 0)) {
        res.error = "CreatePipe failed";
        return res;
    }
    SetHandleInformation(outRead, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOA si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = outWrite;
    si.hStdError = outWrite;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

    PROCESS_INFORMATION pi{};
    std::string cmdCopy = cmd;
    std::string cwdStr = working_dir.empty() ? std::string() : working_dir.string();
    const char* cwdPtr = cwdStr.empty() ? nullptr : cwdStr.c_str();

    BOOL ok = CreateProcessA(nullptr, cmdCopy.data(), nullptr, nullptr, TRUE,
                             CREATE_NO_WINDOW, nullptr, cwdPtr, &si, &pi);
    CloseHandle(outWrite);
    if (!ok) {
        CloseHandle(outRead);
        res.error = "CreateProcessA failed";
        return res;
    }

    char buf[4096];
    DWORD bytesRead = 0;
    while (ReadFile(outRead, buf, sizeof(buf), &bytesRead, nullptr) && bytesRead > 0) {
        res.stdout_text.append(buf, bytesRead);
    }
    CloseHandle(outRead);

    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exitCode = 1;
    GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    res.exit_code = static_cast<int>(exitCode);
    res.ok = (exitCode == 0);
#else
    FILE* pipe = popen((cmd + " 2>&1").c_str(), "r");
    if (!pipe) {
        res.error = "popen failed";
        return res;
    }
    char buf[4096];
    while (std::fgets(buf, sizeof(buf), pipe) != nullptr) {
        res.stdout_text += buf;
    }
    const int rc = pclose(pipe);
    res.exit_code = rc;
    res.ok = (rc == 0);
    (void)working_dir;
#endif

    const auto t1 = std::chrono::steady_clock::now();
    res.elapsed_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    return res;
}

} // namespace

RuntimeBackends probeBackends(const std::filesystem::path& exe_dir)
{
    RuntimeBackends b;

    hcsInitDesc id{};
    id.struct_size = sizeof(id);
    id.app_name = "hcsinfer";
    id.app_version = 1;
    const bool we_init = (hcsInit(&id) == HCS_SUCCESS);

    uint32_t devCount = 0;
    if (hcsEnumerateDevices(nullptr, &devCount) == HCS_SUCCESS && devCount > 0) {
        std::vector<hcsDeviceInfo> infos(devCount);
        for (auto& inf : infos) inf.struct_size = sizeof(inf);
        if (hcsEnumerateDevices(infos.data(), &devCount) == HCS_SUCCESS) {
            uint32_t chosen = 0;
            for (uint32_t i = 0; i < devCount; ++i) {
                if (infos[i].backend == HCS_BACKEND_VULKAN) {
                    chosen = i;
                    break;
                }
            }
            b.device_name = infos[chosen].name;
            b.active_compute_backend = hcsBackendName(infos[chosen].backend);
            hcsDevice dev = nullptr;
            if (hcsGetDevice(chosen, &dev) == HCS_SUCCESS) {
                hcsMemoryBudget mb{};
                mb.struct_size = sizeof(mb);
                if (hcsGetMemoryBudget(dev, &mb) == HCS_SUCCESS) {
                    b.budget_bytes = mb.budget_bytes;
                    // Conservative 75% cap clamped to 6 GiB per HCSUDA memory policy
                    const uint64_t cap75 = (mb.budget_bytes * 3u) / 4u;
                    const uint64_t sixGiB = 6ull * 1024ull * 1024ull * 1024ull;
                    b.default_cap_bytes = (cap75 < sixGiB) ? cap75 : sixGiB;
                }
            }
        }
    }
    if (we_init) hcsShutdown();

#ifdef _WIN32
    const char* llamaName = "llama-cli.exe";
    const char* llamaFtName = "llama-finetune.exe";
    const char* sdName = "sd-cli.exe";
    const char* whisperName = "whisper-cli.exe";
#else
    const char* llamaName = "llama-cli";
    const char* llamaFtName = "llama-finetune";
    const char* sdName = "sd-cli";
    const char* whisperName = "whisper-cli";
#endif

    b.llama_cli = findTool("HCS_LLAMA_CLI", {
        exe_dir / llamaName,
        "D:/HCSScratch/bin-llama-vk/llama-cli.exe",
        "D:/HCSScratch/build-llama-vk/bin/Release/llama-cli.exe",
        "D:/HCSScratch/build-llama-vk/bin/llama-cli.exe",
    });
    b.has_llama = !b.llama_cli.empty();

    b.llama_finetune = findTool("HCS_LLAMA_FINETUNE", {
        exe_dir / llamaFtName,
        "D:/HCSScratch/bin-llama-vk/llama-finetune.exe",
        "D:/HCSScratch/build-llama-vk/bin/Release/llama-finetune.exe",
        "D:/HCSScratch/build-llama-vk/bin/llama-finetune.exe",
    });
    b.has_llama_finetune = !b.llama_finetune.empty();

    b.llama_quantize = findTool("HCS_LLAMA_QUANTIZE", {
        exe_dir / "llama-quantize.exe",
        "D:/HCSScratch/bin-llama-vk/llama-quantize.exe",
    });
    b.has_llama_quantize = !b.llama_quantize.empty();

    b.llama_server = findTool("HCS_LLAMA_SERVER", {
        exe_dir / "llama-server.exe",
        "D:/HCSScratch/bin-llama-vk/llama-server.exe",
    });
    b.has_llama_server = !b.llama_server.empty();

    b.sd_cli = findTool("HCS_SD_CLI", {
        exe_dir / sdName,
        "D:/HCSScratch/bin-sd-vk/sd-cli.exe",
        "D:/HCSScratch/build-sd-vk/bin/Release/sd-cli.exe",
        "D:/HCSScratch/build-sd-vk/bin/sd-cli.exe",
    });
    b.has_sd = !b.sd_cli.empty();

    b.whisper_cli = findTool("HCS_WHISPER_CLI", {
        exe_dir / whisperName,
        "D:/HCSScratch/build-whisper-vk/bin/Release/whisper-cli.exe",
        "D:/HCSScratch/build-whisper-vk/bin/whisper-cli.exe",
    });
    b.has_whisper = !b.whisper_cli.empty();

#ifdef _WIN32
    b.python_exe = findTool("HCS_PYTHON", {
        "C:/Program Files/Python314/python.exe",
    });
#else
    b.python_exe = findTool("HCS_PYTHON", {"/usr/bin/python3"});
#endif
    b.has_python_onnx = !b.python_exe.empty();

    return b;
}

std::string backendsToJson(const RuntimeBackends& b)
{
    std::ostringstream oss;
    oss << "{"
        << "\"device\":\"" << escapeJsonString(b.device_name) << "\","
        << "\"compute_backend\":\"" << escapeJsonString(b.active_compute_backend) << "\","
        << "\"budget_bytes\":" << b.budget_bytes << ","
        << "\"default_cap_bytes\":" << b.default_cap_bytes << ","
        << "\"llama_cli\":" << (b.has_llama ? ("\"" + escapeJsonString(b.llama_cli.string()) + "\"") : "null") << ","
        << "\"llama_finetune\":" << (b.has_llama_finetune ? ("\"" + escapeJsonString(b.llama_finetune.string()) + "\"") : "null") << ","
        << "\"sd_cli\":" << (b.has_sd ? ("\"" + escapeJsonString(b.sd_cli.string()) + "\"") : "null") << ","
        << "\"whisper_cli\":" << (b.has_whisper ? ("\"" + escapeJsonString(b.whisper_cli.string()) + "\"") : "null") << ","
        << "\"python_onnx\":" << (b.has_python_onnx ? ("\"" + escapeJsonString(b.python_exe.string()) + "\"") : "null")
        << "}";
    return oss.str();
}

ExecResult runLlm(const RuntimeBackends& b, const LlmRequest& req)
{
    ExecResult res;
    if (!b.has_llama) {
        res.error = "llama-cli backend not found (set HCS_LLAMA_CLI)";
        return res;
    }
    if (!std::filesystem::is_regular_file(req.model)) {
        res.error = "model file not found: " + req.model.string();
        return res;
    }
    std::ostringstream cmd;
    cmd << quoteArg(b.llama_cli.string())
        << " -m " << quoteArg(absPathStr(req.model))
        << " -p " << quoteArg(req.prompt)
        << " -n " << req.max_tokens
        << " -c " << req.ctx_size
        << " -ngl " << (req.use_vulkan ? req.gpu_layers : 0)
        << " --no-display-prompt --single-turn";
    return runProcess(cmd.str(), b.llama_cli.parent_path());
}

bool validateImageRequest(const ImageRequest& req, std::string& error)
{
    if (req.diffusion_model.empty()) {
        error = "diffusion model is required";
        return false;
    }
    std::error_code ec;
    if (!std::filesystem::is_regular_file(req.diffusion_model, ec)) {
        error = "diffusion model not found: " + req.diffusion_model.string();
        return false;
    }
    if (req.prompt.empty()) {
        error = "prompt is required";
        return false;
    }
    if (req.width == 0 || req.height == 0 || req.steps == 0) {
        error = "width, height and steps must be positive";
        return false;
    }
    if (!(req.strength >= 0.0f && req.strength <= 1.0f)) {
        error = "strength must be in [0, 1]";
        return false;
    }
    if (req.init_image.empty() && req.strength != 0.75f) {
        error = "--strength requires --init-img";
        return false;
    }
    if (!req.init_image.empty()) {
        ec.clear();
        if (!std::filesystem::is_regular_file(req.init_image, ec)) {
            error = "init image not found: " + req.init_image.string();
            return false;
        }
    }
    if (!req.lora_dir.empty()) {
        ec.clear();
        if (!std::filesystem::is_directory(req.lora_dir, ec)) {
            error = "LoRA directory not found: " + req.lora_dir.string();
            return false;
        }
    }
    return true;
}

std::string buildImageCommand(const RuntimeBackends& b, const ImageRequest& req)
{
    std::ostringstream cmd;
    cmd << quoteArg(b.sd_cli.string())
        << " --diffusion-model " << quoteArg(absPathStr(req.diffusion_model));
    if (!req.llm_encoder.empty()) cmd << " --llm " << quoteArg(absPathStr(req.llm_encoder));
    if (!req.vae.empty()) cmd << " --vae " << quoteArg(absPathStr(req.vae));
    if (!req.init_image.empty()) {
        cmd << " --init-img " << quoteArg(absPathStr(req.init_image))
            << " --strength " << req.strength;
    }
    if (!req.lora_dir.empty()) cmd << " --lora-model-dir " << quoteArg(absPathStr(req.lora_dir));
    if (req.offload_to_cpu) cmd << " --offload-to-cpu";
    if (req.vae_tiling) cmd << " --vae-tiling";
    cmd << " --diffusion-fa"
        << " -p " << quoteArg(req.prompt)
        << " -W " << req.width
        << " -H " << req.height
        << " --steps " << req.steps
        << " --cfg-scale " << req.cfg_scale
        << " -o " << quoteArg(absPathStr(req.output_path));
    return cmd.str();
}

AgentSmokeResult runAgentSmoke(const RuntimeBackends& b, const std::filesystem::path& model)
{
    struct Task { const char* id; const char* prompt; const char* expect; };
    const Task tasks[] = {
        {"swe_cuda_vecadd", "Write only a 1-line CUDA kernel body for c[i] = a[i] + b[i];", "a[i]"},
        {"swe_hcs_cli", "Reply with the exact HCSUDA CLI tool name that inspects GGUF files:", "hcsgguf"},
        {"swe_quant_q4", "Which 4-bit block quantization format does HddRamStreamBuffer support (Q4_0 or Q9_9)?", "Q4_0"}
    };
    AgentSmokeResult out;
    out.total = sizeof(tasks) / sizeof(tasks[0]);
    std::ostringstream json;
    json << "{\"model\":\"" << escapeJsonString(model.filename().string())
         << "\",\"kind\":\"3-prompt-local-smoke-not-swe-bench\",\"tasks\":[";
    for (size_t t = 0; t < out.total; ++t) {
        LlmRequest lreq;
        lreq.model = model;
        lreq.prompt = tasks[t].prompt;
        lreq.max_tokens = 24;
        lreq.ctx_size = 512;
        const auto res = runLlm(b, lreq);
        out.total_ms += res.elapsed_ms;
        const bool ok = res.ok && res.stdout_text.find(tasks[t].expect) != std::string::npos;
        if (ok) ++out.passed;
        if (t > 0) json << ",";
        json << "{\"id\":\"" << tasks[t].id << "\",\"passed\":" << (ok ? "true" : "false")
             << ",\"elapsed_ms\":" << res.elapsed_ms << "}";
    }
    json << "],\"passed\":" << out.passed << ",\"total\":" << out.total
         << ",\"pass_rate\":" << (static_cast<double>(out.passed) / out.total)
         << ",\"total_ms\":" << out.total_ms << "}";
    out.json = json.str();
    return out;
}

ExecResult runImage(const RuntimeBackends& b, const ImageRequest& req)
{
    ExecResult res;
    if (!b.has_sd) {
        res.error = "sd-cli backend not found (set HCS_SD_CLI)";
        return res;
    }
    std::string error;
    if (!validateImageRequest(req, error)) {
        res.error = error;
        return res;
    }
    return runProcess(buildImageCommand(b, req), b.sd_cli.parent_path());
}

ExecResult runVideo(const RuntimeBackends& b, const VideoRequest& req)
{
    ExecResult res;
    if (!b.has_sd) {
        res.error = "sd-cli backend not found (set HCS_SD_CLI)";
        return res;
    }
    if (!std::filesystem::is_regular_file(req.diffusion_model)) {
        res.error = "video diffusion model not found: " + req.diffusion_model.string();
        return res;
    }
    std::ostringstream cmd;
    cmd << quoteArg(b.sd_cli.string())
        << " -M vid_gen"
        << " --diffusion-model " << quoteArg(absPathStr(req.diffusion_model));
    if (!req.t5xxl.empty()) cmd << " --t5xxl " << quoteArg(absPathStr(req.t5xxl));
    if (!req.vae.empty()) cmd << " --vae " << quoteArg(absPathStr(req.vae));
    if (req.offload_to_cpu) cmd << " --offload-to-cpu";
    if (req.vae_on_cpu) cmd << " --vae-on-cpu";
    cmd << " --diffusion-fa"
        << " -p " << quoteArg(req.prompt)
        << " -W " << req.width
        << " -H " << req.height
        << " --video-frames " << req.frames
        << " --steps " << req.steps
        << " --cfg-scale " << req.cfg_scale
        << " -o " << quoteArg(absPathStr(req.output_path));
    return runProcess(cmd.str(), b.sd_cli.parent_path());
}

ExecResult runStt(const RuntimeBackends& b, const SttRequest& req)
{
    ExecResult res;
    if (!b.has_whisper) {
        res.error = "whisper-cli backend not found (set HCS_WHISPER_CLI)";
        return res;
    }
    if (!std::filesystem::is_regular_file(req.model)) {
        res.error = "whisper model not found: " + req.model.string();
        return res;
    }
    if (!std::filesystem::is_regular_file(req.audio_wav)) {
        res.error = "audio file not found: " + req.audio_wav.string();
        return res;
    }
    std::ostringstream cmd;
    cmd << quoteArg(b.whisper_cli.string())
        << " -m " << quoteArg(absPathStr(req.model))
        << " -f " << quoteArg(absPathStr(req.audio_wav))
        << " -l " << quoteArg(req.language);
    if (!req.use_vulkan) cmd << " -ng";
    return runProcess(cmd.str(), b.whisper_cli.parent_path());
}

ExecResult runTts(const RuntimeBackends& b, const TtsRequest& req,
                  const std::filesystem::path& helper_script)
{
    ExecResult res;
    if (!b.has_python_onnx) {
        res.error = "python onnxruntime host not found (set HCS_PYTHON)";
        return res;
    }
    if (!std::filesystem::is_regular_file(helper_script)) {
        res.error = "TTS helper script not found: " + helper_script.string();
        return res;
    }
    std::ostringstream cmd;
    cmd << quoteArg(b.python_exe.string())
        << " " << quoteArg(helper_script.string())
        << " --engine " << quoteArg(req.engine)
        << " --model " << quoteArg(req.model.string())
        << " --text " << quoteArg(req.text)
        << " --voice " << quoteArg(req.voice)
        << " --output " << quoteArg(req.output_wav.string());
    if (!req.config_or_voices.empty()) {
        cmd << " --extra " << quoteArg(req.config_or_voices.string());
    }
    return runProcess(cmd.str());
}

ExecResult runQuantize(const RuntimeBackends& b, const QuantizeRequest& req)
{
    ExecResult res;
    if (!b.has_llama_quantize) {
        res.error = "llama-quantize backend not found (set HCS_LLAMA_QUANTIZE)";
        return res;
    }
    if (!std::filesystem::is_regular_file(req.input_gguf)) {
        res.error = "input GGUF not found: " + req.input_gguf.string();
        return res;
    }
    std::ostringstream cmd;
    cmd << quoteArg(b.llama_quantize.string())
        << " " << quoteArg(absPathStr(req.input_gguf))
        << " " << quoteArg(absPathStr(req.output_gguf))
        << " " << quoteArg(req.quant_type);
    return runProcess(cmd.str(), b.llama_quantize.parent_path());
}

} // namespace hcs::inference
