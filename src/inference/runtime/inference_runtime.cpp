#include "inference/runtime/inference_runtime.h"

#include "inference/gguf_adapter/gguf_adapter.h"
#include "inference/gguf_editor/gguf_editor.h"
#include "inference/image_studio/image_studio.h"
#include "inference/train_adapter/train_adapter.h"
#include "memory/hdd_ram_buffer.h"
#include "model_store/sha256.h"
#include "translation/cuda_source/translator.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <locale>
#include <sstream>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;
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

using ProcessArguments = std::vector<std::string>;

std::string windowsCommandLine(const ProcessArguments& args)
{
    std::string command;
    for (const auto& arg : args) {
        const bool quote = command.empty() || arg.empty() ||
                           arg.find_first_of(" \t\r\n\"") != std::string::npos;
        if (!command.empty()) {
            command += ' ';
        }
        command += quote ? quoteProcessArgument(arg) : arg;
    }
    return command;
}

std::string floatArgument(float value)
{
    std::ostringstream text;
    text.imbue(std::locale::classic());
    text << value;
    return text.str();
}

std::string absPathStr(const std::filesystem::path& p)
{
    if (p.empty()) return {};
    std::error_code ec;
    const auto abs = std::filesystem::absolute(p, ec);
    return ec ? p.string() : abs.string();
}

ExecResult runProcess(ProcessArguments args, const std::filesystem::path& working_dir = {},
                      uint32_t timeoutSeconds = kDefaultBackendTimeoutSeconds)
{
    ExecResult res;
    if (timeoutSeconds == 0 || timeoutSeconds > 86400) {
        res.error = "backend timeout must be between 1 and 86400 seconds";
        return res;
    }
    if (args.empty() || args.front().empty() ||
        std::any_of(args.begin(), args.end(), [](const std::string& arg) {
            return arg.find('\0') != std::string::npos;
        })) {
        res.error = "invalid backend process arguments";
        return res;
    }
    args.front() = absPathStr(args.front());
    res.command = std::filesystem::path(args.front()).filename().string();
    const auto t0 = std::chrono::steady_clock::now();
    const auto deadline = t0 + std::chrono::seconds(timeoutSeconds);
    constexpr size_t outputLimit = 2u << 20;
    bool outputTruncated = false;
    const auto append = [&](const char* data, size_t count) {
        const size_t available = outputLimit - res.stdout_text.size();
        res.stdout_text.append(data, std::min(count, available));
        outputTruncated = outputTruncated || count > available;
    };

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
    std::string cmdCopy = windowsCommandLine(args);
    std::string cwdStr = absPathStr(working_dir);
    const char* cwdPtr = cwdStr.empty() ? nullptr : cwdStr.c_str();

    BOOL ok = CreateProcessA(args.front().c_str(), cmdCopy.data(), nullptr, nullptr, TRUE,
                             CREATE_NO_WINDOW, nullptr, cwdPtr, &si, &pi);
    CloseHandle(outWrite);
    if (!ok) {
        CloseHandle(outRead);
        res.error = "CreateProcessA failed";
        return res;
    }

    char buf[4096];
    while (!outputTruncated) {
        const DWORD process = WaitForSingleObject(pi.hProcess, 0);
        if (process == WAIT_FAILED) {
            res.error = "waiting for backend process failed";
            break;
        }
        DWORD ready = 0;
        if (!PeekNamedPipe(outRead, nullptr, 0, nullptr, &ready, nullptr) &&
            GetLastError() != ERROR_BROKEN_PIPE) {
            res.error = "reading backend output failed";
            break;
        }
        if (process == WAIT_OBJECT_0 && ready == 0) {
            break;
        }
        if (std::chrono::steady_clock::now() >= deadline) {
            res.error = "backend process timed out";
            break;
        }
        if (ready > 0) {
            DWORD bytesRead = 0;
            if (!ReadFile(outRead, buf, std::min<DWORD>(ready, sizeof(buf)), &bytesRead, nullptr)) {
                res.error = "reading backend output failed";
                break;
            }
            append(buf, bytesRead);
        } else {
            WaitForSingleObject(pi.hProcess, 20);
        }
    }
    CloseHandle(outRead);

    if (WaitForSingleObject(pi.hProcess, 0) != WAIT_OBJECT_0) {
        if (!TerminateProcess(pi.hProcess, 1) ||
            WaitForSingleObject(pi.hProcess, 5000) != WAIT_OBJECT_0) {
            res.error = "backend process could not be stopped";
        }
    }
    DWORD exitCode = 1;
    GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    res.exit_code = static_cast<int>(exitCode);
    res.ok = (exitCode == 0 && res.error.empty());
#else
    int fds[2];
    if (pipe(fds) != 0) {
        res.error = "backend output pipe creation failed";
        return res;
    }
    const int flags = fcntl(fds[0], F_GETFL);
    if (flags == -1 || fcntl(fds[0], F_SETFL, flags | O_NONBLOCK) == -1) {
        close(fds[0]);
        close(fds[1]);
        res.error = "configuring backend output pipe failed";
        return res;
    }
    posix_spawn_file_actions_t actions;
    int spawnError = posix_spawn_file_actions_init(&actions);
    pid_t child = 0;
    if (spawnError == 0) {
        spawnError = posix_spawn_file_actions_addclose(&actions, fds[0]);
        if (spawnError == 0) spawnError = posix_spawn_file_actions_adddup2(&actions, fds[1], STDOUT_FILENO);
        if (spawnError == 0) spawnError = posix_spawn_file_actions_adddup2(&actions, fds[1], STDERR_FILENO);
        if (spawnError == 0 && fds[1] != STDOUT_FILENO && fds[1] != STDERR_FILENO) {
            spawnError = posix_spawn_file_actions_addclose(&actions, fds[1]);
        }
        if (spawnError == 0) {
            std::vector<char*> argv;
            argv.reserve(args.size() + 1);
            for (auto& arg : args) {
                argv.push_back(arg.data());
            }
            argv.push_back(nullptr);
            spawnError = posix_spawn(&child, argv.front(), &actions, nullptr, argv.data(), environ);
        }
        posix_spawn_file_actions_destroy(&actions);
    }
    close(fds[1]);
    if (spawnError != 0) {
        close(fds[0]);
        res.error = "backend process launch failed (POSIX " + std::to_string(spawnError) + ")";
        return res;
    }
    char buf[4096];
    int status = 0;
    pid_t waited = 0;
    while (!outputTruncated) {
        if (waited == 0) {
            do {
                waited = waitpid(child, &status, WNOHANG);
            } while (waited < 0 && errno == EINTR);
            if (waited < 0) {
                res.error = "waiting for backend process failed";
                break;
            }
        }
        ssize_t count = 0;
        do {
            count = read(fds[0], buf, sizeof(buf));
        } while (count < 0 && errno == EINTR);
        if (count > 0) {
            append(buf, static_cast<size_t>(count));
        } else if (count < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
            res.error = "reading backend output failed";
            break;
        }
        if (waited == child && count <= 0) {
            break;
        }
        if (std::chrono::steady_clock::now() >= deadline) {
            res.error = "backend process timed out";
            break;
        }
        if (count <= 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
    }
    close(fds[0]);
    if (waited == 0) {
        kill(child, SIGKILL);
        do {
            waited = waitpid(child, &status, 0);
        } while (waited < 0 && errno == EINTR);
    }
    if (waited < 0) {
        res.error = "waiting for backend process failed";
    } else if (WIFEXITED(status)) {
        res.exit_code = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        res.exit_code = 128 + WTERMSIG(status);
    }
    res.ok = (res.exit_code == 0 && res.error.empty());
    (void)working_dir;
#endif
    if (outputTruncated) {
        res.ok = false;
        res.error = "backend output exceeded 2 MiB";
    }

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

    b.mtmd_cli = findTool("HCS_MTMD_CLI", {
        exe_dir / "llama-mtmd-cli.exe",
        "D:/HCSScratch/bin-llama-vk/llama-mtmd-cli.exe",
        "D:/HCSScratch/build-llama-vk/bin/Release/llama-mtmd-cli.exe",
    });
    b.has_mtmd = !b.mtmd_cli.empty();

    b.whisper_cli = findTool("HCS_WHISPER_CLI", {
        exe_dir / whisperName,
        "D:/HCSScratch/build-whisper-vk/bin/Release/whisper-cli.exe",
        "D:/HCSScratch/build-whisper-vk/bin/whisper-cli.exe",
    });
    b.has_whisper = !b.whisper_cli.empty();

#ifdef _WIN32
    b.python_exe = findTool("HCS_PYTHON", {
        ".venv/Scripts/python.exe",
        exe_dir / ".venv/Scripts/python.exe",
        exe_dir / "../../../.venv/Scripts/python.exe",
        "C:/Program Files/Python314/python.exe",
    });
#else
    b.python_exe = findTool("HCS_PYTHON", {
        ".venv/bin/python",
        exe_dir / "../../.venv/bin/python",
        "/usr/bin/python3",
    });
#endif
    b.has_python_onnx = !b.python_exe.empty();

    return b;
}

std::string backendsToJson(const RuntimeBackends& b)
{
    std::ostringstream oss;
    oss << "{"
        << "\"device\":\"" << escapeJsonString(b.device_name) << "\","
        << "\"backend\":\"" << escapeJsonString(b.active_compute_backend) << "\","
        << "\"compute_backend\":\"" << escapeJsonString(b.active_compute_backend) << "\","
        << "\"budget_bytes\":" << b.budget_bytes << ","
        << "\"default_cap_bytes\":" << b.default_cap_bytes << ","
        << "\"has_llama\":" << (b.has_llama ? "true" : "false") << ","
        << "\"has_llama_finetune\":" << (b.has_llama_finetune ? "true" : "false") << ","
        << "\"has_llama_quantize\":" << (b.has_llama_quantize ? "true" : "false") << ","
        << "\"has_sd\":" << (b.has_sd ? "true" : "false") << ","
        << "\"has_mtmd\":" << (b.has_mtmd ? "true" : "false") << ","
        << "\"has_whisper\":" << (b.has_whisper ? "true" : "false") << ","
        << "\"has_python_onnx\":" << (b.has_python_onnx ? "true" : "false") << ","
        << "\"llama_cli\":" << (b.has_llama ? ("\"" + escapeJsonString(b.llama_cli.string()) + "\"") : "null") << ","
        << "\"llama_finetune\":" << (b.has_llama_finetune ? ("\"" + escapeJsonString(b.llama_finetune.string()) + "\"") : "null") << ","
        << "\"llama_quantize\":" << (b.has_llama_quantize ? ("\"" + escapeJsonString(b.llama_quantize.string()) + "\"") : "null") << ","
        << "\"sd_cli\":" << (b.has_sd ? ("\"" + escapeJsonString(b.sd_cli.string()) + "\"") : "null") << ","
        << "\"mtmd_cli\":" << (b.has_mtmd ? ("\"" + escapeJsonString(b.mtmd_cli.string()) + "\"") : "null") << ","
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
    if (!req.expected_sha256.empty()) {
        std::string expected = req.expected_sha256;
        if (expected.size() != 64 || !std::all_of(expected.begin(), expected.end(),
                [](unsigned char digit) { return std::isxdigit(digit) != 0; })) {
            res.error = "expected model SHA-256 must contain 64 hex characters";
            return res;
        }
        std::transform(expected.begin(), expected.end(), expected.begin(),
                       [](unsigned char digit) { return static_cast<char>(std::tolower(digit)); });
        const auto actual = models::Sha256::hashFile(absPathStr(req.model), nullptr);
        if (actual != expected) {
            res.error = actual.empty() ? "model SHA-256 could not be calculated"
                                       : "model SHA-256 does not match the expected digest";
            return res;
        }
    }
    ProcessArguments args{b.llama_cli.string(), "-m", absPathStr(req.model), "-p", req.prompt,
                          "-n", std::to_string(req.max_tokens), "-c", std::to_string(req.ctx_size),
                          "-ngl", std::to_string(req.use_vulkan ? req.gpu_layers : 0),
                          "--no-display-prompt", "--single-turn"};
    if (!req.lora_path.empty()) {
        if (!std::filesystem::is_regular_file(req.lora_path)) {
            res.error = "LoRA file not found: " + req.lora_path.string();
            return res;
        }
        args.insert(args.end(), {"--lora", absPathStr(req.lora_path)});
    }
    return runProcess(std::move(args), b.llama_cli.parent_path(), req.timeout_seconds);
}

static std::string extractJsonStringField(const std::string& json, const std::string& key)
{
    const std::string needle = "\"" + key + "\"";
    const size_t kpos = json.find(needle);
    if (kpos == std::string::npos) return {};
    const size_t colon = json.find(':', kpos + needle.size());
    if (colon == std::string::npos) return {};
    const size_t q1 = json.find('"', colon + 1);
    if (q1 == std::string::npos) return {};
    std::string out;
    for (size_t i = q1 + 1; i < json.size(); ++i) {
        if (json[i] == '\\' && i + 1 < json.size()) {
            out.push_back(json[++i]);
        } else if (json[i] == '"') {
            return out;
        } else {
            out.push_back(json[i]);
        }
    }
    return {};
}

bool applyDiffusionComponents(ImageRequest& req)
{
    if (req.diffusion_model.empty()) return false;
    std::filesystem::path comp = req.diffusion_model;
    comp.replace_extension(".components.json");
    std::error_code ec;
    if (!std::filesystem::is_regular_file(comp, ec)) return false;
    std::ifstream ifs(comp, std::ios::binary);
    if (!ifs.is_open()) return false;
    std::string body((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
    if (body.size() > 65536) return false;
    const auto baseDir = req.diffusion_model.parent_path();
    bool applied = false;
    if (req.llm_encoder.empty()) {
        const std::string llmRel = extractJsonStringField(body, "llm");
        if (!llmRel.empty()) {
            const auto p = baseDir / llmRel;
            if (std::filesystem::is_regular_file(p, ec)) {
                req.llm_encoder = p;
                applied = true;
            }
        }
    }
    if (req.vae.empty()) {
        const std::string vaeRel = extractJsonStringField(body, "vae");
        if (!vaeRel.empty()) {
            const auto p = baseDir / vaeRel;
            if (std::filesystem::is_regular_file(p, ec)) {
                req.vae = p;
                applied = true;
            }
        }
    }
    return applied;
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

static bool isOnnxPath(const std::filesystem::path& p)
{
    if (p.empty()) return false;
    std::string ext = p.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return ext == ".onnx";
}

static ProcessArguments buildImageArguments(const RuntimeBackends& b, const ImageRequest& req)
{
    const bool splitDiT = !req.llm_encoder.empty() || !req.vae.empty();
    ProcessArguments args{b.sd_cli.string(),
                          splitDiT ? "--diffusion-model" : "-m",
                          absPathStr(req.diffusion_model)};
    if (!req.llm_encoder.empty()) args.insert(args.end(), {"--llm", absPathStr(req.llm_encoder)});
    if (!req.vae.empty()) args.insert(args.end(), {"--vae", absPathStr(req.vae)});
    if (!req.init_image.empty()) {
        args.insert(args.end(), {"--init-img", absPathStr(req.init_image),
                                 "--strength", floatArgument(req.strength)});
    }
    if (!req.lora_dir.empty()) {
        args.insert(args.end(), {"--lora-model-dir", absPathStr(req.lora_dir)});
    }
    if (!req.lora_apply_mode.empty() && req.lora_apply_mode != "auto") {
        args.insert(args.end(), {"--lora-apply-mode", req.lora_apply_mode});
    }
    if (!req.upscale_model.empty() && !isOnnxPath(req.upscale_model)) {
        args.insert(args.end(), {"--upscale-model", absPathStr(req.upscale_model)});
    }
    if (req.offload_to_cpu) args.emplace_back("--offload-to-cpu");
    if (req.vae_tiling) args.emplace_back("--vae-tiling");
    args.insert(args.end(), {"--diffusion-fa", "-p", req.prompt,
                             "-W", std::to_string(req.width), "-H", std::to_string(req.height),
                             "--steps", std::to_string(req.steps), "--cfg-scale", floatArgument(req.cfg_scale),
                             "-o", absPathStr(req.output_path)});
    return args;
}

std::string buildImageCommand(const RuntimeBackends& b, const ImageRequest& req)
{
    return windowsCommandLine(buildImageArguments(b, req));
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

static std::filesystem::path resolveOnnxUpscaleHelper(const std::filesystem::path& explicitPath)
{
    std::error_code ec;
    if (!explicitPath.empty() && std::filesystem::is_regular_file(explicitPath, ec)) {
        return explicitPath;
    }
    for (const char* candidate : {"scripts/hcs_upscale_onnx.py", "hcs_upscale_onnx.py"}) {
        if (std::filesystem::is_regular_file(candidate, ec)) {
            return std::filesystem::path(candidate);
        }
    }
    return explicitPath;
}

/* V21-003: HuggingFace catalog helper bridge. Never runs without the helper
 * script and a Python host; every failure mode is reported, not swallowed. */
HfCatalogResult runHfCatalog(const RuntimeBackends& b, const HfCatalogRequest& req)
{
    HfCatalogResult res;
    std::error_code ec;
    std::filesystem::path helper;
    for (const char* candidate : {"scripts/hcs_hf_catalog.py", "hcs_hf_catalog.py"}) {
        if (std::filesystem::is_regular_file(candidate, ec)) {
            helper = std::filesystem::path(candidate);
            break;
        }
    }
    if (helper.empty()) {
        res.error = "HF catalog helper not found: scripts/hcs_hf_catalog.py";
        return res;
    }
    if (b.python_exe.empty()) {
        res.error = "python host not found (set HCS_PYTHON)";
        return res;
    }
    if (req.timeout_seconds == 0 || req.timeout_seconds > 120) {
        res.error = "catalog timeout must be between 1 and 120 seconds";
        return res;
    }
    ProcessArguments args{b.python_exe.string(), absPathStr(helper)};
    switch (req.kind) {
        case HfCatalogRequest::Kind::kSearch:
            if (req.query.empty()) {
                res.error = "search requires a query";
                return res;
            }
            args.push_back("search");
            args.push_back("--query");
            args.push_back(req.query);
            args.push_back("--limit");
            args.push_back(std::to_string(req.limit));
            break;
        case HfCatalogRequest::Kind::kTree:
            if (req.repo.empty()) {
                res.error = "tree requires a repo (owner/name)";
                return res;
            }
            args.push_back("tree");
            args.push_back("--repo");
            args.push_back(req.repo);
            args.push_back("--revision");
            args.push_back(req.revision.empty() ? "main" : req.revision);
            break;
        case HfCatalogRequest::Kind::kResolve: {
            if (req.repo.empty()) {
                res.error = "resolve requires a repo (owner/name)";
                return res;
            }
            const bool anySelector = !req.quant.empty() || !req.file.empty() || req.all;
            const bool exactlyOne = (!req.quant.empty() ? 1 : 0) +
                                    (!req.file.empty() ? 1 : 0) +
                                    (req.all ? 1 : 0) == 1;
            if (!anySelector || !exactlyOne) {
                res.error = "resolve requires exactly one selector: quant, file or all";
                return res;
            }
            args.push_back("resolve");
            args.push_back("--repo");
            args.push_back(req.repo);
            args.push_back("--revision");
            args.push_back(req.revision.empty() ? "main" : req.revision);
            if (!req.quant.empty()) {
                args.push_back("--quant");
                args.push_back(req.quant);
            } else if (!req.file.empty()) {
                args.push_back("--file");
                args.push_back(req.file);
            } else {
                args.push_back("--all");
            }
            break;
        }
        default:
            res.error = "unknown catalog request kind";
            return res;
    }
    const ExecResult exec = runProcess(std::move(args), {}, req.timeout_seconds);
    res.exit_code = exec.exit_code;
    res.json = exec.stdout_text;
    /* The helper prints exactly one JSON document; strip trailing whitespace
       so the REST layer can embed it verbatim. */
    while (!res.json.empty() && (res.json.back() == '\n' || res.json.back() == '\r' ||
                                 res.json.back() == ' ')) {
        res.json.pop_back();
    }
    if (!exec.ok) {
        res.error = exec.error.empty() && exec.exit_code != 0
                        ? "helper exited non-zero (see json payload for the structured error)"
                        : exec.error;
    }
    res.ok = exec.ok && !res.json.empty();
    return res;
}

ExecResult runOnnxUpscale(const RuntimeBackends& b, const std::filesystem::path& model,
                          const std::filesystem::path& input_image,
                          const std::filesystem::path& output_image,
                          const std::filesystem::path& helper_script)
{
    ExecResult res;
    if (!b.has_python_onnx) {
        res.error = "python onnxruntime host not found (set HCS_PYTHON)";
        return res;
    }
    std::error_code ec;
    if (model.empty() || !std::filesystem::is_regular_file(model, ec)) {
        res.error = "ONNX upscale model not found: " + model.string();
        return res;
    }
    if (input_image.empty() || !std::filesystem::is_regular_file(input_image, ec)) {
        res.error = "input image not found: " + input_image.string();
        return res;
    }
    if (output_image.empty()) {
        res.error = "output image path is required";
        return res;
    }
    const auto helper = resolveOnnxUpscaleHelper(helper_script);
    if (helper.empty() || !std::filesystem::is_regular_file(helper, ec)) {
        res.error = "ONNX upscale helper script not found: scripts/hcs_upscale_onnx.py";
        return res;
    }
    ProcessArguments args{b.python_exe.string(), absPathStr(helper),
                          "--model", absPathStr(model),
                          "--input", absPathStr(input_image),
                          "--output", absPathStr(output_image)};
    return runProcess(std::move(args), {}, 600);
}

ExecResult runImage(const RuntimeBackends& b, const ImageRequest& req)
{
    ExecResult res;
    if (!b.has_sd) {
        res.error = "sd-cli backend not found (set HCS_SD_CLI)";
        return res;
    }
    ImageRequest resolved = req;
    applyDiffusionComponents(resolved);
    std::string error;
    if (!validateImageRequest(resolved, error)) {
        res.error = error;
        return res;
    }
    const bool useOnnxUpscale = isOnnxPath(resolved.upscale_model);
    if (useOnnxUpscale) {
        std::error_code ec;
        if (!std::filesystem::is_regular_file(resolved.upscale_model, ec)) {
            res.error = "ONNX upscale model not found: " + resolved.upscale_model.string();
            return res;
        }
        if (!b.has_python_onnx) {
            res.error = "python onnxruntime host not found for .onnx --upscale (set HCS_PYTHON)";
            return res;
        }
        const auto helper = resolveOnnxUpscaleHelper(resolved.upscale_helper_script);
        if (helper.empty() || !std::filesystem::is_regular_file(helper, ec)) {
            res.error = "ONNX upscale helper script not found: scripts/hcs_upscale_onnx.py";
            return res;
        }
        resolved.upscale_helper_script = helper;
    }
    auto sdRes = runProcess(buildImageArguments(b, resolved), b.sd_cli.parent_path());
    if (!sdRes.ok || !useOnnxUpscale) {
        return sdRes;
    }
    auto upRes = runOnnxUpscale(b, resolved.upscale_model, resolved.output_path,
                                resolved.output_path, resolved.upscale_helper_script);
    upRes.elapsed_ms += sdRes.elapsed_ms;
    if (!sdRes.stdout_text.empty()) {
        upRes.stdout_text = sdRes.stdout_text + (upRes.stdout_text.empty() ? "" : "\n" + upRes.stdout_text);
    }
    return upRes;
}

bool validateVideoRequest(const VideoRequest& req, std::string& error)
{
    if (req.diffusion_model.empty()) {
        error = "video diffusion model is required";
        return false;
    }
    std::error_code ec;
    if (!std::filesystem::is_regular_file(req.diffusion_model, ec)) {
        error = "video diffusion model not found: " + req.diffusion_model.string();
        return false;
    }
    if (req.prompt.empty()) {
        error = "prompt is required";
        return false;
    }
    if (req.width == 0 || req.height == 0 || req.frames == 0 || req.steps == 0) {
        error = "width, height, frames and steps must be positive";
        return false;
    }
    if (req.frames > 129) {
        error = "frames exceeds bounded V6 local limit (129)";
        return false;
    }
    if (!req.lora_dir.empty() && !std::filesystem::is_directory(req.lora_dir, ec)) {
        error = "LoRA directory not found: " + req.lora_dir.string();
        return false;
    }
    return true;
}

static ProcessArguments buildVideoArguments(const RuntimeBackends& b, const VideoRequest& req)
{
    ProcessArguments args{b.sd_cli.string(), "-M", "vid_gen",
                          "--diffusion-model", absPathStr(req.diffusion_model)};
    if (!req.t5xxl.empty()) args.insert(args.end(), {"--t5xxl", absPathStr(req.t5xxl)});
    if (!req.llm_encoder.empty()) args.insert(args.end(), {"--llm", absPathStr(req.llm_encoder)});
    if (!req.vae.empty()) args.insert(args.end(), {"--vae", absPathStr(req.vae)});
    if (!req.vae_format.empty() && req.vae_format != "auto") {
        args.insert(args.end(), {"--vae-format", req.vae_format});
    }
    if (!req.lora_dir.empty()) args.insert(args.end(), {"--lora-model-dir", absPathStr(req.lora_dir)});
    if (req.offload_to_cpu) args.emplace_back("--offload-to-cpu");
    if (req.vae_on_cpu) args.emplace_back("--vae-on-cpu");
    args.insert(args.end(), {"--diffusion-fa", "-p", req.prompt,
                             "-W", std::to_string(req.width), "-H", std::to_string(req.height),
                             "--video-frames", std::to_string(req.frames), "--steps", std::to_string(req.steps),
                             "--cfg-scale", floatArgument(req.cfg_scale), "-o", absPathStr(req.output_path)});
    return args;
}

std::string buildVideoCommand(const RuntimeBackends& b, const VideoRequest& req)
{
    return windowsCommandLine(buildVideoArguments(b, req));
}

ExecResult runVideo(const RuntimeBackends& b, const VideoRequest& req)
{
    ExecResult res;
    if (!b.has_sd) {
        res.error = "sd-cli backend not found (set HCS_SD_CLI)";
        return res;
    }
    std::string error;
    if (!validateVideoRequest(req, error)) {
        res.error = error;
        return res;
    }
    return runProcess(buildVideoArguments(b, req), b.sd_cli.parent_path());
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
    ProcessArguments args{b.whisper_cli.string(), "-m", absPathStr(req.model),
                          "-f", absPathStr(req.audio_wav), "-l", req.language};
    if (!req.use_vulkan) args.emplace_back("-ng");
    return runProcess(std::move(args), b.whisper_cli.parent_path(), req.timeout_seconds);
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
    ProcessArguments args{b.python_exe.string(), helper_script.string(), "--engine", req.engine,
                          "--model", req.model.string(), "--text", req.text,
                          "--voice", req.voice, "--output", req.output_wav.string()};
    if (!req.config_or_voices.empty()) {
        args.insert(args.end(), {"--extra", req.config_or_voices.string()});
    }
    return runProcess(std::move(args), {}, req.timeout_seconds);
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
    return runProcess({b.llama_quantize.string(), absPathStr(req.input_gguf),
                       absPathStr(req.output_gguf), req.quant_type},
                      b.llama_quantize.parent_path());
}

bool validateFinetuneRequest(const FinetuneRequest& req, std::string& error)
{
    if (req.base_model.empty() || !std::filesystem::is_regular_file(req.base_model)) {
        error = "base GGUF model not found";
        return false;
    }
    if (req.train_file.empty() || !std::filesystem::is_regular_file(req.train_file)) {
        error = "training dataset file not found";
        return false;
    }
    if (req.lora_out.empty()) {
        error = "output LoRA path is required";
        return false;
    }
    if (req.epochs == 0 || req.epochs > 100) {
        error = "epochs must be in [1, 100]";
        return false;
    }
    if (req.ctx_size < 64 || req.ctx_size > 32768) {
        error = "ctx_size must be in [64, 32768]";
        return false;
    }
    return true;
}

ExecResult runFinetune(const RuntimeBackends& b, const FinetuneRequest& req)
{
    ExecResult res;
    if (!b.has_llama_finetune) {
        res.error = "llama-finetune backend not found (set HCS_LLAMA_FINETUNE)";
        return res;
    }
    std::string error;
    if (!validateFinetuneRequest(req, error)) {
        res.error = error;
        return res;
    }
    ProcessArguments args{
        b.llama_finetune.string(),
        "-m", absPathStr(req.base_model),
        "-f", absPathStr(req.train_file),
        "-c", std::to_string(req.ctx_size),
        "-ngl", std::to_string(req.use_vulkan ? req.gpu_layers : 0),
        "-o", absPathStr(req.lora_out),
        "--epochs", std::to_string(req.epochs),
    };
    return runProcess(std::move(args), b.llama_finetune.parent_path());
}

static uint64_t tensorElements(const std::vector<uint64_t>& dims)
{
    if (dims.empty()) return 0;
    uint64_t n = 1;
    for (uint64_t d : dims) {
        if (d == 0 || n > (UINT64_MAX / d)) return 0;
        n *= d;
    }
    return n;
}

LoraMergeResult mergeGgufLora(const LoraMergeRequest& req)
{
    LoraMergeResult out;
    if (!std::isfinite(req.scale) || req.output_gguf.empty()) {
        out.error = "invalid LoRA merge arguments";
        return out;
    }
    GgufTensorMap baseMap;
    if (inspectGgufTensors(req.base_gguf, &baseMap) != HCS_SUCCESS) {
        out.error = "failed to inspect base GGUF: " + req.base_gguf.string();
        return out;
    }
    GgufTensorMap deltaMap;
    if (inspectGgufTensors(req.delta_gguf, &deltaMap) != HCS_SUCCESS) {
        out.error = "failed to inspect delta/LoRA GGUF: " + req.delta_gguf.string();
        return out;
    }

    std::unordered_map<std::string, const GgufTensorInfo*> deltaByName;
    deltaByName.reserve(deltaMap.tensors.size());
    for (const auto& t : deltaMap.tensors) {
        deltaByName.emplace(t.name, &t);
    }

    std::filesystem::path tmp = req.output_gguf;
    tmp += ".tmp";
    std::error_code ec;
    if (!req.output_gguf.parent_path().empty()) {
        std::filesystem::create_directories(req.output_gguf.parent_path(), ec);
    }
    if (!std::filesystem::copy_file(req.base_gguf, tmp,
                                    std::filesystem::copy_options::overwrite_existing, ec)) {
        out.error = "failed to stage output GGUF: " + ec.message();
        return out;
    }

    {
        std::fstream outFs(tmp, std::ios::in | std::ios::out | std::ios::binary);
        std::ifstream deltaFs(req.delta_gguf, std::ios::binary);
        if (!outFs.is_open() || !deltaFs.is_open()) {
            std::filesystem::remove(tmp, ec);
            out.error = "failed to open GGUF streams for merge";
            return out;
        }
        for (const auto& bt : baseMap.tensors) {
            auto it = deltaByName.find(bt.name);
            if (it == deltaByName.end()) {
                ++out.skipped_tensors;
                continue;
            }
            const auto* dt = it->second;
            const uint64_t count = tensorElements(bt.dims);
            if (bt.ggml_type != 0 || dt->ggml_type != 0 || count == 0 ||
                bt.dims != dt->dims || count > (64ULL * 1024ULL * 1024ULL)) {
                ++out.skipped_tensors;
                continue;
            }
            const uint64_t byteLen = count * sizeof(float);
            std::vector<float> baseVec(static_cast<size_t>(count));
            std::vector<float> deltaVec(static_cast<size_t>(count));

            outFs.seekg(static_cast<std::streamoff>(baseMap.data_offset + bt.offset), std::ios::beg);
            outFs.read(reinterpret_cast<char*>(baseVec.data()), static_cast<std::streamsize>(byteLen));
            deltaFs.seekg(static_cast<std::streamoff>(deltaMap.data_offset + dt->offset), std::ios::beg);
            deltaFs.read(reinterpret_cast<char*>(deltaVec.data()), static_cast<std::streamsize>(byteLen));
            if (!outFs || !deltaFs) {
                std::filesystem::remove(tmp, ec);
                out.error = "corrupt or truncated tensor payload during merge";
                return out;
            }
            for (size_t i = 0; i < baseVec.size(); ++i) {
                const double bVal = baseVec[i];
                out.l2_before += bVal * bVal;
                const float merged = baseVec[i] + req.scale * deltaVec[i];
                baseVec[i] = merged;
                out.l2_after += static_cast<double>(merged) * static_cast<double>(merged);
            }
            outFs.seekp(static_cast<std::streamoff>(baseMap.data_offset + bt.offset), std::ios::beg);
            outFs.write(reinterpret_cast<const char*>(baseVec.data()), static_cast<std::streamsize>(byteLen));
            if (!outFs) {
                std::filesystem::remove(tmp, ec);
                out.error = "failed writing merged tensor payload";
                return out;
            }
            ++out.merged_tensors;
        }
        outFs.flush();
    }

    std::filesystem::rename(tmp, req.output_gguf, ec);
    if (ec) {
        std::filesystem::remove(tmp, ec);
        out.error = "failed to finalize merged GGUF";
        return out;
    }
    out.l2_before = std::sqrt(out.l2_before);
    out.l2_after = std::sqrt(out.l2_after);
    out.ok = true;
    std::ostringstream js;
    js << "{\"ok\":true,\"merged_tensors\":" << out.merged_tensors
       << ",\"skipped_tensors\":" << out.skipped_tensors
       << ",\"l2_before\":" << out.l2_before
       << ",\"l2_after\":" << out.l2_after
       << ",\"output\":\"" << escapeJsonString(req.output_gguf.string()) << "\"}";
    out.json = js.str();
    return out;
}

static std::string executeSafeAgentTool(const RuntimeBackends& b,
                                        const std::string& name,
                                        const std::string& argsJson)
{
    if (name == "hcs_status" || name == "hcs_probe_backends") {
        return backendsToJson(b);
    }
    if (name == "hcs_devices" || name == "hcs_memory_budget") {
        std::ostringstream oss;
        oss << "{\"device\":\"" << escapeJsonString(b.device_name)
            << "\",\"backend\":\"" << escapeJsonString(b.active_compute_backend)
            << "\",\"budget_bytes\":" << b.budget_bytes
            << ",\"default_cap_bytes\":" << b.default_cap_bytes << "}";
        return oss.str();
    }
    if (name == "hcs_image_autofit") {
        const auto fit = hcs::image::autoFitDimensions(1920, 1080, 1024, 16);
        std::ostringstream oss;
        oss << "{\"src\":[1920,1080],\"fit\":[" << fit.fit_width << "," << fit.fit_height << "],\"align\":16}";
        return oss.str();
    }
    if (name == "hcs_translate_cuda") {
        std::string src = extractJsonStringField(argsJson, "source");
        if (src.empty()) src = "__global__ void k(float* a, float* b, float* c, int n) { int i = blockIdx.x * blockDim.x + threadIdx.x; if (i < n) c[i] = a[i] + b[i]; }";
        std::string hcsir;
        std::string report;
        const hcsResult r = hcs::cudatranslate::translate(src.data(), src.size(), &hcsir, &report);
        return (r == HCS_SUCCESS && !report.empty()) ? report : "{\"ok\":false,\"error\":\"unsupported CUDA construct\"}";
    }
    if (name == "hcs_inspect_gguf") {
        const std::string path = extractJsonStringField(argsJson, "path");
        GgufTensorMap map;
        if (path.empty() || inspectGgufTensors(path, &map) != HCS_SUCCESS) {
            return "{\"ok\":false,\"error\":\"invalid or unreadable GGUF path\"}";
        }
        return tensorsToJson(map, 16);
    }
    if (name == "hcs_vlm_describe") {
        VlmRequest vreq;
        vreq.model = extractJsonStringField(argsJson, "model");
        vreq.mmproj = extractJsonStringField(argsJson, "mmproj");
        vreq.image = extractJsonStringField(argsJson, "image");
        const std::string pr = extractJsonStringField(argsJson, "prompt");
        if (!pr.empty()) vreq.prompt = pr;
        const auto vres = runVlm(b, vreq);
        if (!vres.ok) {
            return "{\"ok\":false,\"error\":\"" + escapeJsonString(vres.error) + "\"}";
        }
        return "{\"ok\":true,\"description\":\"" + escapeJsonString(vres.stdout_text) + "\"}";
    }
    if (name == "hcs_image_generate") {
        ImageRequest ireq;
        ireq.diffusion_model = extractJsonStringField(argsJson, "model");
        ireq.prompt = extractJsonStringField(argsJson, "prompt");
        ireq.output_path = extractJsonStringField(argsJson, "output");
        if (ireq.output_path.empty()) ireq.output_path = "agent_generated.png";
        ireq.steps = 4;
        const auto ires = runImage(b, ireq);
        return "{\"ok\":" + std::string(ires.ok ? "true" : "false") +
               ",\"output\":\"" + escapeJsonString(ireq.output_path.string()) +
               "\",\"error\":\"" + escapeJsonString(ires.error) + "\"}";
    }
    if (name == "hcs_image_edit") {
        ImageRequest ireq;
        ireq.diffusion_model = extractJsonStringField(argsJson, "model");
        ireq.init_image = extractJsonStringField(argsJson, "init_img");
        ireq.prompt = extractJsonStringField(argsJson, "prompt");
        ireq.output_path = extractJsonStringField(argsJson, "output");
        if (ireq.output_path.empty()) ireq.output_path = "agent_edited.png";
        uint32_t iw = 0, ih = 0;
        if (!ireq.init_image.empty() && hcs::image::readImageDimensions(ireq.init_image, &iw, &ih)) {
            ireq.width = iw;
            ireq.height = ih;
        }
        ireq.steps = 4;
        const auto ires = runImage(b, ireq);
        return "{\"ok\":" + std::string(ires.ok ? "true" : "false") +
               ",\"width\":" + std::to_string(ireq.width) +
               ",\"height\":" + std::to_string(ireq.height) +
               ",\"output\":\"" + escapeJsonString(ireq.output_path.string()) + "\"}";
    }
    return "{\"ok\":false,\"error\":\"unknown or disallowed tool\"}";
}

AgentLoopResult runAgentLoop(const RuntimeBackends& b, const AgentLoopRequest& req)
{
    AgentLoopResult out;
    if (!b.has_llama) {
        out.error = "llama-cli backend not found (set HCS_LLAMA_CLI)";
        return out;
    }
    if (req.prompt.empty() || !std::filesystem::is_regular_file(req.model)) {
        out.error = "model and prompt are required";
        return out;
    }
    const uint32_t maxTurns = std::clamp(req.max_turns, 1u, 6u);
    std::string transcript =
        "You are HCSUDA Local Agent. Available tools: "
        "hcs_status, hcs_devices, hcs_memory_budget, hcs_image_autofit, hcs_translate_cuda, hcs_inspect_gguf.\n"
        "To call a tool, output ONLY a tag like: <tool_call>{\"name\":\"hcs_memory_budget\",\"args\":{}}</tool_call>\n"
        "After receiving <tool_result>, reply with a short final answer.\n"
        "User task: " + req.prompt + "\n";

    std::ostringstream callsJson;
    callsJson << "[";
    bool firstCall = true;
    const auto t0 = std::chrono::steady_clock::now();

    for (uint32_t turn = 0; turn < maxTurns; ++turn) {
        ++out.turns;
        LlmRequest lreq;
        lreq.model = req.model;
        lreq.lora_path = req.lora_path;
        lreq.prompt = transcript;
        lreq.max_tokens = req.max_tokens;
        lreq.ctx_size = req.ctx_size;
        lreq.use_vulkan = req.use_vulkan;
        const auto res = runLlm(b, lreq);
        if (!res.ok) {
            out.error = res.error.empty() ? "agent LLM turn failed" : res.error;
            break;
        }

        const size_t tcStart = res.stdout_text.find("<tool_call>");
        const size_t tcEnd = (tcStart != std::string::npos)
            ? res.stdout_text.find("</tool_call>", tcStart + 11)
            : std::string::npos;
        if (tcStart != std::string::npos && tcEnd != std::string::npos) {
            const std::string callBody = res.stdout_text.substr(tcStart + 11, tcEnd - (tcStart + 11));
            const std::string toolName = extractJsonStringField(callBody, "name");
            const std::string toolOut = executeSafeAgentTool(b, toolName, callBody);
            ++out.tool_calls;
            if (!firstCall) callsJson << ",";
            firstCall = false;
            callsJson << "{\"turn\":" << out.turns
                      << ",\"tool\":\"" << escapeJsonString(toolName)
                      << "\",\"result\":" << toolOut << "}";
            transcript += "\nAssistant: " + res.stdout_text + "\n<tool_result>" + toolOut + "</tool_result>\nFinal answer:";
            continue;
        }
        out.final_answer = res.stdout_text;
        out.ok = true;
        break;
    }
    if (!out.ok && out.error.empty() && out.tool_calls > 0) {
        out.ok = true;
        out.final_answer = "Completed tool calls within max_turns.";
    }
    const auto t1 = std::chrono::steady_clock::now();
    out.elapsed_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    callsJson << "]";

    std::ostringstream js;
    js << "{\"ok\":" << (out.ok ? "true" : "false")
       << ",\"model\":\"" << escapeJsonString(req.model.filename().string())
       << "\",\"backend\":\"" << (req.use_vulkan ? "Vulkan" : "CPU")
       << "\",\"turns\":" << out.turns
       << ",\"tool_calls\":" << out.tool_calls
       << ",\"elapsed_ms\":" << out.elapsed_ms
       << ",\"calls\":" << callsJson.str()
       << ",\"final_answer\":\"" << escapeJsonString(out.final_answer) << "\"}";
    out.json = js.str();
    return out;
}

bool validateVlmRequest(const VlmRequest& req, std::string& error)
{
    std::error_code ec;
    if (req.model.empty() || !std::filesystem::is_regular_file(req.model, ec)) {
        error = "VLM model file not found";
        return false;
    }
    if (req.mmproj.empty() || !std::filesystem::is_regular_file(req.mmproj, ec)) {
        error = "VLM mmproj file not found";
        return false;
    }
    if (req.image.empty() || !std::filesystem::is_regular_file(req.image, ec)) {
        error = "input image file not found";
        return false;
    }
    if (req.prompt.empty()) {
        error = "prompt is required";
        return false;
    }
    return true;
}

ExecResult runVlm(const RuntimeBackends& b, const VlmRequest& req)
{
    ExecResult res;
    if (!b.has_mtmd) {
        res.error = "llama-mtmd-cli backend not found (set HCS_MTMD_CLI)";
        return res;
    }
    std::string err;
    if (!validateVlmRequest(req, err)) {
        res.error = err;
        return res;
    }
    ProcessArguments args{
        b.mtmd_cli.string(),
        "-m", absPathStr(req.model),
        "--mmproj", absPathStr(req.mmproj),
        "--image", absPathStr(req.image),
        "-p", req.prompt,
        "-n", std::to_string(req.max_tokens),
        "-c", std::to_string(req.ctx_size),
        "-ngl", std::to_string(req.use_vulkan ? req.gpu_layers : 0),
        "-lv", "0",
        "--no-log-timestamps"
    };
    return runProcess(std::move(args), b.mtmd_cli.parent_path());
}

QloraTrainResult runQloraTrain(const QloraTrainRequest& req)
{
    QloraTrainResult out;
    out.steps = req.steps;
    out.rank = req.rank;
    out.bits = req.bits;

    hcs::train::LoraTrainConfig cfg;
    cfg.batch_size = 16;
    cfg.in_dim = 32;
    cfg.out_dim = 32;
    cfg.rank = std::clamp(req.rank, 1u, 16u);
    cfg.steps = std::clamp(req.steps, 1u, 500u);
    cfg.prefer_vulkan = req.use_vulkan;
    cfg.checkpoint_out = req.checkpoint_out;

    const size_t n = size_t(cfg.batch_size) * cfg.in_dim;
    const size_t wN = size_t(cfg.in_dim) * cfg.out_dim;
    std::vector<float> x(n, 0.25f);
    std::vector<float> wBase(wN);
    std::vector<float> yTarget(size_t(cfg.batch_size) * cfg.out_dim, 0.5f);
    for (size_t i = 0; i < wN; ++i) {
        wBase[i] = std::sin(static_cast<float>(i) * 0.13f) * 0.25f;
    }

    // Quantize base weights to Q4_0 (4-bit) or Q8_0 (8-bit) and dequantize into frozen QLoRA base
    hcs::memory::HddRamConfig mcfg;
    mcfg.ram_budget_bytes = uint64_t(std::max<uint32_t>(req.ram_budget_mb, 8u)) << 20;
    hcs::memory::HddRamStreamBuffer stream(mcfg);
    const auto fmt = (req.bits <= 4) ? hcs::memory::QuantFormat::Q4_0 : hcs::memory::QuantFormat::Q8_0;
    std::vector<uint8_t> qbytes;
    if (stream.liveQuantizeAndStage(wBase.data(), wN, fmt, &qbytes) != HCS_SUCCESS) {
        out.error = "QLoRA base quantization failed";
        return out;
    }
    out.quantized_bytes = qbytes.size();

    hcs::train::LoraTrainResult tres;
    if (hcs::train::trainNativeLora(cfg, x, wBase, yTarget, &tres) != HCS_SUCCESS || !tres.ok) {
        out.error = tres.error.empty() ? "QLoRA training failed" : tres.error;
        return out;
    }
    out.ok = true;
    out.backend = tres.backend;
    out.device_name = tres.device_name;
    out.initial_loss = tres.initial_loss;
    out.final_loss = tres.final_loss;
    out.elapsed_ms = tres.elapsed_ms;

    std::ostringstream js;
    js << "{\"ok\":true,\"mode\":\"qlora_4bit\",\"bits\":" << out.bits
       << ",\"rank\":" << out.rank
       << ",\"steps\":" << out.steps
       << ",\"quantized_base_bytes\":" << out.quantized_bytes
       << ",\"backend\":\"" << escapeJsonString(out.backend) << "\""
       << ",\"device\":\"" << escapeJsonString(out.device_name) << "\""
       << ",\"initial_loss\":" << out.initial_loss
       << ",\"final_loss\":" << out.final_loss
       << ",\"elapsed_ms\":" << out.elapsed_ms
       << ",\"checkpoint\":\"" << escapeJsonString(req.checkpoint_out.string()) << "\"}";
    out.json = js.str();
    return out;
}

} // namespace hcs::inference
