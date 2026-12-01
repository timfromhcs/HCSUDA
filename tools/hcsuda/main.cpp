#include "hcsuda/hcsuda.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace {

void printHelp()
{
    std::printf(
        "HCSUDA %s — Unified Compute & Local AI Studio CLI\n"
        "usage: hcsuda <command> [args...]\n\n"
        "Runtime & Tools:\n"
        "  doctor        device, Vulkan & memory budget diagnostics (hcsdoctor)\n"
        "  bench         compute kernel benchmarks (hcsbench)\n"
        "  cc            HCSIR compiler & GLSL lowering (hcscc)\n"
        "  port          CUDA source migration & binary inspect (hcsport)\n"
        "  gguf          GGUF tensor inspection & J-Space editor (hcsgguf)\n"
        "  studio        launch local Control Center REST server & UI (hcsbridge-rest)\n"
        "  mcp           launch MCP stdio/HTTP bridge (hcsbridge-mcp)\n\n"
        "AI & Multimodal (delegated to hcsinfer):\n"
        "  probe | llm | image | video | stt | tts | train | train-scratch\n"
        "  autoresearch | finetune | quantize | lora-merge | stream-quant\n"
        "  image-studio | agent | agent-bench\n",
        hcsGetVersionString());
}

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

int spawnSibling(const std::filesystem::path& dir, const std::string& exeStem,
                 const std::vector<std::string>& args)
{
#ifdef _WIN32
    const auto exe = dir / (exeStem + ".exe");
    if (!std::filesystem::is_regular_file(exe)) {
        std::fprintf(stderr, "hcsuda: sibling tool not found: %s\n", exe.string().c_str());
        return 127;
    }
    std::string cmd = "\"" + exe.string() + "\"";
    for (const auto& a : args) {
        cmd += " \"";
        for (size_t i = 0; i < a.size(); ++i) {
            if (a[i] == '"') cmd += "\\\"";
            else cmd.push_back(a[i]);
        }
        cmd += "\"";
    }
    STARTUPINFOA si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    std::vector<char> mutableCmd(cmd.begin(), cmd.end());
    mutableCmd.push_back('\0');
    if (!CreateProcessA(exe.string().c_str(), mutableCmd.data(), nullptr, nullptr, TRUE, 0,
                        nullptr, nullptr, &si, &pi)) {
        std::fprintf(stderr, "hcsuda: failed to launch %s\n", exe.string().c_str());
        return 1;
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return static_cast<int>(code);
#else
    const auto exe = dir / exeStem;
    if (!std::filesystem::is_regular_file(exe)) {
        std::fprintf(stderr, "hcsuda: sibling tool not found: %s\n", exe.string().c_str());
        return 127;
    }
    pid_t pid = fork();
    if (pid == 0) {
        std::vector<char*> cargs;
        std::string exeStr = exe.string();
        cargs.push_back(const_cast<char*>(exeStr.c_str()));
        for (const auto& a : args) cargs.push_back(const_cast<char*>(a.c_str()));
        cargs.push_back(nullptr);
        execv(exeStr.c_str(), cargs.data());
        _exit(127);
    }
    int status = 1;
    if (waitpid(pid, &status, 0) < 0) return 1;
    return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
#endif
}

} // namespace

int main(int argc, char** argv)
{
    if (argc < 2 || std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h") {
        printHelp();
        return argc < 2 ? 0 : 0;
    }
    const std::string cmd = argv[1];
    if (cmd == "--version" || cmd == "version") {
        std::printf("HCSUDA %s\n", hcsGetVersionString());
        return 0;
    }

    const auto dir = selfDir(argv[0]);
    std::vector<std::string> rest;
    for (int i = 2; i < argc; ++i) rest.emplace_back(argv[i]);

    if (cmd == "doctor") return spawnSibling(dir, "hcsdoctor", rest);
    if (cmd == "bench") return spawnSibling(dir, "hcsbench", rest);
    if (cmd == "cc") return spawnSibling(dir, "hcscc", rest);
    if (cmd == "port") return spawnSibling(dir, "hcsport", rest);
    if (cmd == "gguf") return spawnSibling(dir, "hcsgguf", rest);
    if (cmd == "studio" || cmd == "rest") return spawnSibling(dir, "hcsbridge-rest", rest);
    if (cmd == "mcp") return spawnSibling(dir, "hcsbridge-mcp", rest);
    if (cmd == "infer") return spawnSibling(dir, "hcsinfer", rest);

    // Direct AI/Studio subcommands forward to hcsinfer
    std::vector<std::string> inferArgs;
    inferArgs.push_back(cmd);
    inferArgs.insert(inferArgs.end(), rest.begin(), rest.end());
    return spawnSibling(dir, "hcsinfer", inferArgs);
}
