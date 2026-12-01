#include "hcsuda/hcsuda.h"
#include "inference/image_studio/image_studio.h"
#include "inference/runtime/inference_runtime.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace {

std::filesystem::path selfDir(const char* argv0)
{
#ifdef _WIN32
    wchar_t buf[MAX_PATH] = {};
    if (GetModuleFileNameW(nullptr, buf, MAX_PATH) > 0) {
        return std::filesystem::path(buf).parent_path();
    }
#endif
    if (argv0 && *argv0) {
        std::error_code ec;
        auto p = std::filesystem::weakly_canonical(argv0, ec);
        if (!ec) return p.parent_path();
    }
    return std::filesystem::current_path();
}

std::filesystem::path discoverDefaultModel()
{
    std::vector<std::filesystem::path> candidates = {
        "models/qwen2.5-1.5b-instruct-q4_k_m.gguf",
        "models/Qwen3-1.7B-Q4_K_M.gguf",
        "D:/HCSUDA/models/qwen2.5-1.5b-instruct-q4_k_m.gguf",
        "D:/AI/models/Qwen3-4B-Instruct-2507-Q4_K_M.gguf",
    };
#ifdef _WIN32
    if (const char* localApp = std::getenv("LOCALAPPDATA")) {
        const auto userModels = std::filesystem::path(localApp) / "HCSUDA" / "Models";
        std::error_code ec;
        if (std::filesystem::is_directory(userModels, ec)) {
            for (const auto& entry : std::filesystem::directory_iterator(userModels, ec)) {
                if (entry.is_regular_file() && entry.path().extension() == ".gguf") {
                    candidates.insert(candidates.begin(), entry.path());
                    break;
                }
            }
        }
    }
#endif
    std::error_code ec;
    for (const auto& c : candidates) {
        if (std::filesystem::is_regular_file(c, ec)) return c;
    }
    return {};
}

struct BackendGuard {
#ifdef _WIN32
    PROCESS_INFORMATION pi{};
    bool started = false;
    void start(const std::filesystem::path& exeDir)
    {
        const auto restExe = exeDir / "hcsbridge-rest.exe";
        if (!std::filesystem::is_regular_file(restExe)) return;
        std::string cmd = "\"" + restExe.string() + "\" --port 8429";
        STARTUPINFOA si{};
        si.cb = sizeof(si);
        std::vector<char> mutableCmd(cmd.begin(), cmd.end());
        mutableCmd.push_back('\0');
        if (CreateProcessA(restExe.string().c_str(), mutableCmd.data(), nullptr, nullptr, FALSE,
                           CREATE_NO_WINDOW, nullptr, exeDir.string().c_str(), &si, &pi)) {
            started = true;
        }
    }
    ~BackendGuard()
    {
        if (started) {
            TerminateProcess(pi.hProcess, 0);
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
        }
    }
#else
    bool started = false;
    void start(const std::filesystem::path&) {}
#endif
};

void printHelp()
{
    std::printf(
        "hcscoder (HCSUDA %s) — Local Agentic Coding & Multimodal CLI\n"
        "Usage: hcscoder [--model <gguf>] [--lora <gguf>] [--no-backend] [-p \"<prompt>\"]\n\n"
        "Interactive Slash Commands:\n"
        "  /help                  show commands\n"
        "  /status                show Vulkan/CPU device, UMA budget & MCP tools\n"
        "  /model <path>          switch active GGUF model\n"
        "  /vlm <img_path> <q>    analyze image with local VLM (llama-mtmd-cli)\n"
        "  /image <prompt>        generate image locally (sd-cli)\n"
        "  /edit <img_path> <p>   edit image preserving 1:1 input size\n"
        "  /exit                  quit hcscoder\n",
        hcsGetVersionString());
}

} // namespace

int main(int argc, char** argv)
{
    std::filesystem::path modelPath;
    std::filesystem::path loraPath;
    std::string oneShotPrompt;
    bool autoBackend = true;
    bool useVulkan = true;

    for (int i = 1; i < argc; ++i) {
        if ((std::strcmp(argv[i], "--help") == 0 || std::strcmp(argv[i], "-h") == 0)) {
            printHelp();
            return 0;
        } else if (std::strcmp(argv[i], "--model") == 0 && i + 1 < argc) {
            modelPath = argv[++i];
        } else if (std::strcmp(argv[i], "--lora") == 0 && i + 1 < argc) {
            loraPath = argv[++i];
        } else if (std::strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            oneShotPrompt = argv[++i];
        } else if (std::strcmp(argv[i], "--no-backend") == 0) {
            autoBackend = false;
        } else if (std::strcmp(argv[i], "--cpu") == 0) {
            useVulkan = false;
        }
    }

    const auto exeDir = selfDir(argv[0]);
    const auto backends = hcs::inference::probeBackends(exeDir);
    if (modelPath.empty()) {
        modelPath = discoverDefaultModel();
    }

    BackendGuard bg;
    if (autoBackend) {
        bg.start(exeDir);
    }

    if (!oneShotPrompt.empty()) {
        if (modelPath.empty()) {
            std::fprintf(stderr, "hcscoder: no local GGUF model found; pass --model <path>\n");
            return 2;
        }
        hcs::inference::AgentLoopRequest req;
        req.model = modelPath;
        req.lora_path = loraPath;
        req.prompt = oneShotPrompt;
        req.use_vulkan = useVulkan;
        req.max_turns = 4;
        const auto res = hcs::inference::runAgentLoop(backends, req);
        std::printf("%s\n", res.json.c_str());
        return res.ok ? 0 : 1;
    }

    std::printf("HCSUDA Coder (%s) | Device: %s (%s) | REST: %s\n",
                hcsGetVersionString(),
                backends.device_name.c_str(),
                backends.active_compute_backend.c_str(),
                bg.started ? "http://127.0.0.1:8429/ui/" : "disabled");
    std::printf("Model: %s | Type /help for commands, /exit to quit.\n",
                modelPath.empty() ? "<none — use /model path.gguf>" : modelPath.string().c_str());

    std::string line;
    while (true) {
        std::printf("\nhcscoder> ");
        std::fflush(stdout);
        if (!std::getline(std::cin, line)) break;
        if (line.empty()) continue;
        if (line == "/exit" || line == "/quit") break;
        if (line == "/help") {
            printHelp();
            continue;
        }
        if (line == "/status") {
            std::printf("%s\n", hcs::inference::backendsToJson(backends).c_str());
            continue;
        }
        if (line.rfind("/model ", 0) == 0) {
            modelPath = line.substr(7);
            std::printf("Active model: %s\n", modelPath.string().c_str());
            continue;
        }
        if (modelPath.empty()) {
            std::printf("No model configured. Use /model <path.gguf>\n");
            continue;
        }
        hcs::inference::AgentLoopRequest req;
        req.model = modelPath;
        req.lora_path = loraPath;
        req.prompt = line;
        req.use_vulkan = useVulkan;
        const auto res = hcs::inference::runAgentLoop(backends, req);
        std::printf("%s\n", res.ok ? res.final_answer.c_str() : res.error.c_str());
    }
    return 0;
}
