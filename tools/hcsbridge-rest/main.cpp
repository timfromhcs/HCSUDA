/*
 * HCSBridge REST — local-first HTTP service.
 *
 * Binds to 127.0.0.1 by default. Remote binding requires the explicit `--lan` opt-in, which
 * also requires a 6-digit pairing code that a LAN client exchanges once for the bearer token via
 * POST /api/v1/mobile/pair. A random bearer token is generated per process and printed to stderr,
 * never to stdout or a log file in the repo. Requires a running HCS runtime; all responses come
 * from real API queries.
 */

#include "api/rest/rest_server.h"
#include "core/internal.h"
#include "hcsuda/hcsuda.h"
#include "inference/runtime/inference_runtime.h"
#include "service/download_jobs.h"
#include "service/settings.h"
#include "service/translation_jobs.h"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <shellapi.h>

#include <csignal>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <memory>
#include <random>
#include <string>
#include <thread>

namespace {

volatile sig_atomic_t g_stop = 0;

void onSignal(int) { g_stop = 1; }

/* 6-digit pairing code from a non-deterministic source. Brute force is bounded by the server
 * request rate limit; the operator reads the code off the console once. */
std::string generatePairingCode()
{
    std::random_device device;
    std::mt19937 generator(device());
    std::uniform_int_distribution<int> digit(0, 9);
    std::string code;
    code.reserve(6);
    for (int i = 0; i < 6; ++i) {
        code.push_back(static_cast<char>('0' + digit(generator)));
    }
    return code;
}

bool sendAll(SOCKET socket, const std::string& bytes)
{
    size_t sent = 0;
    while (sent < bytes.size()) {
        const int result = ::send(socket, bytes.data() + sent,
                                  static_cast<int>(bytes.size() - sent), 0);
        if (result <= 0) {
            return false;
        }
        sent += static_cast<size_t>(result);
    }
    return true;
}

/* V38-003 (partial, honest): SSE responses are framed as HTTP chunked
 * transfer encoding, one chunk per SSE event, instead of Content-Length.
 * Generation itself is still buffered inside handleRequest (the handler
 * builds the full event string) — live producer callbacks are the
 * documented follow-up in docs/v38/SSE_DESIGN.md. */
bool sendAnswer(SOCKET socket, const std::string& answer)
{
    const size_t split = answer.find("\r\n\r\n");
    if (split == std::string::npos || answer.find("text/event-stream") == std::string::npos) {
        return sendAll(socket, answer);
    }
    const std::string headers = answer.substr(0, split);
    const std::string body = answer.substr(split + 4);
    std::string outHeaders;
    size_t pos = 0;
    while (pos < headers.size()) {
        const size_t eol = headers.find("\r\n", pos);
        const std::string line = headers.substr(pos, eol == std::string::npos ? std::string::npos : eol - pos);
        if (line.rfind("Content-Length:", 0) != 0) {
            outHeaders += line + "\r\n";
        }
        if (eol == std::string::npos) {
            break;
        }
        pos = eol + 2;
    }
    outHeaders += "Transfer-Encoding: chunked\r\nCache-Control: no-cache\r\n\r\n";
    if (!sendAll(socket, outHeaders)) {
        return false;
    }
    size_t bpos = 0;
    while (bpos < body.size()) {
        const size_t boundary = body.find("\n\n", bpos);
        const size_t end = boundary == std::string::npos ? body.size() : boundary + 2;
        const std::string chunk = body.substr(bpos, end - bpos);
        char sizeLine[32];
        std::snprintf(sizeLine, sizeof(sizeLine), "%zx\r\n", chunk.size());
        if (!sendAll(socket, sizeLine) || !sendAll(socket, chunk) || !sendAll(socket, "\r\n")) {
            return false;
        }
        bpos = end;
    }
    return sendAll(socket, "0\r\n\r\n");
}

} // namespace

int main(int argc, char** argv)
{
    hcs::rest::RestConfig config;
    bool experimentalJobs = false;
    bool bindExplicit = false;
    bool openBrowser = false;
    uint16_t discoveryPort = 8711;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--port") == 0 && i + 1 < argc) {
            const int port = std::atoi(argv[++i]);
            if (port < 1024 || port > 65535) {
                std::fprintf(stderr, "port must be 1024..65535\n");
                return 2;
            }
            config.port = static_cast<uint16_t>(port);
        } else if (std::strcmp(argv[i], "--token") == 0 && i + 1 < argc) {
            config.token = argv[++i];
            if (config.token.size() != 64) {
                std::fprintf(stderr, "token must be 64 hex characters\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--experimental-mcp-http") == 0) {
            config.experimentalMcpHttp = true;
        } else if (std::strcmp(argv[i], "--experimental-jobs") == 0) {
            experimentalJobs = true;
        } else if (std::strcmp(argv[i], "--open-browser") == 0) {
            openBrowser = true;
        } else if (std::strcmp(argv[i], "--lan") == 0) {
            config.lanEnabled = true;
        } else if (std::strcmp(argv[i], "--bind") == 0 && i + 1 < argc) {
            config.bindAddress = argv[++i];
            bindExplicit = true;
        } else if (std::strcmp(argv[i], "--pairing-code") == 0 && i + 1 < argc) {
            config.pairingCode = argv[++i];
            if (config.pairingCode.size() != 6) {
                std::fprintf(stderr, "pairing code must be 6 digits\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "--discovery-port") == 0 && i + 1 < argc) {
            const int value = std::atoi(argv[++i]);
            if (value < 1024 || value > 65535) {
                std::fprintf(stderr, "discovery port must be 1024..65535\n");
                return 2;
            }
            discoveryPort = static_cast<uint16_t>(value);
        } else if (std::strcmp(argv[i], "--help") == 0) {
            std::printf("usage: hcsbridge-rest [--port N] [--token 64-hex] [--lan]"
                        " [--bind ADDR] [--pairing-code 6-digits] [--discovery-port N]"
                        " [--experimental-mcp-http] [--experimental-jobs] [--open-browser]\n"
                        "  --lan enables phone pairing and, unless --bind is given, binds 0.0.0.0;"
                        " it also answers UDP discovery on --discovery-port (default 8711).\n"
                        "  --open-browser opens loopback /ui/ in the default browser;"
                        " HCSUDA_NO_BROWSER=1 suppresses it for automated tests.\n");
            return 0;
        }
    }
    if (config.token.empty()) {
        config.token = hcs::rest::generateToken();
    }
    hcs::rest::MobileSession mobileSession;
    config.mobileSession = &mobileSession;
    if (config.lanEnabled && config.pairingCode.empty()) {
        config.pairingCode = generatePairingCode();
    }
    if (config.lanEnabled && !bindExplicit) {
        config.bindAddress = "0.0.0.0"; /* LAN means every interface unless --bind overrides it */
    }
    std::unique_ptr<hcs::service::TranslationJobs> translationJobs;
    if (experimentalJobs) {
        try {
            translationJobs = std::make_unique<hcs::service::TranslationJobs>();
        } catch (const std::exception&) {
            std::fprintf(stderr, "cannot start the translation job worker\n");
            return 1;
        }
        config.translationJobs = translationJobs.get();
    }
    /* V21-005: model download jobs, always available in the bridge process.
       Configuration (python/helper/modelDir) is resolved from the settings
       store plus the backend probe; without a valid model dir the queue
       rejects submissions with invalidRequest (fail closed). */
    std::unique_ptr<hcs::service::DownloadJobs> downloadJobs;
    try {
        downloadJobs = std::make_unique<hcs::service::DownloadJobs>();
        hcs::service::DownloadJobs::StartConfig dc;
        const hcs::inference::RuntimeBackends backends = hcs::inference::probeBackends();
        dc.pythonExe = backends.python_exe.string();
        for (const char* candidate : {"scripts/hcs_hf_download.py", "hcs_hf_download.py"}) {
            std::error_code ec;
            if (std::filesystem::is_regular_file(candidate, ec)) {
                dc.helperScript = std::filesystem::absolute(std::filesystem::path(candidate), ec).string();
                break;
            }
        }
        hcs::service::SettingsStore modelSettings(std::filesystem::path{});
        (void)modelSettings.load();
        dc.modelDir = modelSettings.get().modelDir;
        if (const char* token = std::getenv("HF_TOKEN")) {
            dc.hfToken = token;
        }
        downloadJobs->configure(dc);
        config.downloadJobs = downloadJobs.get();
    } catch (const std::exception&) {
        std::fprintf(stderr, "cannot start the download job worker\n");
        return 1;
    }
    hcs::service::SettingsStore settings(std::filesystem::path{});
    (void)settings.load();
    if (!settings.get().shaderCacheDir.empty()) {
        hcs::setPipelineCacheDir(settings.get().shaderCacheDir);
    }
    if (hcsInit(nullptr) != HCS_SUCCESS) {
        std::fprintf(stderr, "hcsInit failed\n");
        return 1;
    }

    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::fprintf(stderr, "WSAStartup failed\n");
        hcsShutdown();
        return 1;
    }
    const SOCKET listener = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == INVALID_SOCKET) {
        std::fprintf(stderr, "socket failed\n");
        WSACleanup();
        hcsShutdown();
        return 1;
    }
    int reuse = 1;
    ::setsockopt(listener, SOL_SOCKET, SO_REUSEADDR,
                 reinterpret_cast<const char*>(&reuse), sizeof(reuse));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(config.port);
    if (::inet_pton(AF_INET, config.bindAddress.c_str(), &address.sin_addr) != 1) {
        std::fprintf(stderr, "invalid bind address: %s\n", config.bindAddress.c_str());
        closesocket(listener);
        WSACleanup();
        hcsShutdown();
        return 2;
    }
    if (::bind(listener, reinterpret_cast<sockaddr*>(&address), sizeof(address)) ==
            SOCKET_ERROR ||
        ::listen(listener, 8) == SOCKET_ERROR) {
        std::fprintf(stderr, "bind/listen failed on 127.0.0.1:%u\n", config.port);
        closesocket(listener);
        WSACleanup();
        hcsShutdown();
        return 1;
    }

    SOCKET discoverySocket = INVALID_SOCKET;
    std::thread discoveryWorker;
    if (config.lanEnabled) {
        discoverySocket = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        sockaddr_in discoveryAddress{};
        discoveryAddress.sin_family = AF_INET;
        discoveryAddress.sin_port = htons(discoveryPort);
        discoveryAddress.sin_addr.s_addr = htonl(INADDR_ANY);
        DWORD discoveryTimeout = 500;
        const bool ready =
            discoverySocket != INVALID_SOCKET &&
            ::bind(discoverySocket, reinterpret_cast<sockaddr*>(&discoveryAddress),
                   sizeof(discoveryAddress)) != SOCKET_ERROR &&
            ::setsockopt(discoverySocket, SOL_SOCKET, SO_RCVTIMEO,
                         reinterpret_cast<const char*>(&discoveryTimeout),
                         sizeof(discoveryTimeout)) != SOCKET_ERROR;
        if (!ready) {
            std::fprintf(stderr, "UDP discovery unavailable on port %u\n", discoveryPort);
            if (discoverySocket != INVALID_SOCKET) {
                closesocket(discoverySocket);
            }
            discoverySocket = INVALID_SOCKET;
        } else {
            const uint16_t httpPort = config.port;
            discoveryWorker = std::thread([discoverySocket, httpPort]() {
                char request[64];
                while (!g_stop) {
                    sockaddr_in from{};
                    int fromLength = sizeof(from);
                    const int received = ::recvfrom(discoverySocket, request, sizeof(request), 0,
                                                    reinterpret_cast<sockaddr*>(&from), &fromLength);
                    if (received <= 0) {
                        continue;
                    }
                    const std::string text(request, static_cast<size_t>(received));
                    if (text.rfind("HCSUDA-DISCOVER", 0) != 0) {
                        continue; /* ignore anything that is not the discovery magic */
                    }
                    char reply[96];
                    const int length = std::snprintf(
                        reply, sizeof(reply), "{\"service\":\"hcsuda\",\"proto\":1,\"http_port\":%u}",
                        static_cast<unsigned>(httpPort));
                    ::sendto(discoverySocket, reply, length, 0,
                             reinterpret_cast<sockaddr*>(&from), fromLength);
                }
            });
            std::fprintf(stderr, "LAN discovery: send 'HCSUDA-DISCOVER' to udp %s:%u\n",
                         config.bindAddress.c_str(), discoveryPort);
        }
    }

    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);
    if (config.lanEnabled) {
        std::fprintf(stderr, "hcsbridge-rest listening on %s:%u (LAN mode)\n",
                     config.bindAddress.c_str(), config.port);
        std::fprintf(stderr, "pairing code: %s (valid for this process run)\n",
                     config.pairingCode.c_str());
    } else {
        std::fprintf(stderr, "hcsbridge-rest listening on %s:%u (local only)\n",
                     config.bindAddress.c_str(), config.port);
    }
    std::fprintf(stderr, "bearer token: %s\n", config.token.c_str());

    if (openBrowser) {
        const char* noBrowser = std::getenv("HCSUDA_NO_BROWSER");
        const bool suppressed = noBrowser != nullptr && noBrowser[0] != '\0';
        if (!suppressed) {
            const std::string url = "http://127.0.0.1:" + std::to_string(config.port) + "/ui/";
            const HINSTANCE launched = ::ShellExecuteA(nullptr, "open", url.c_str(), nullptr,
                                                       nullptr, SW_SHOWNORMAL);
            if (reinterpret_cast<intptr_t>(launched) <= 32) {
                std::fprintf(stderr, "could not open the default browser; open %s manually\n",
                             url.c_str());
            }
        }
    }

    hcs::rest::RateLimitState limiter; /* one budget per server process, not per connection */
    while (!g_stop) {
        const SOCKET client = ::accept(listener, nullptr, nullptr);
        if (client == INVALID_SOCKET) {
            break;
        }
        constexpr DWORD timeoutMs = 5000;
        if (::setsockopt(client, SOL_SOCKET, SO_RCVTIMEO,
                         reinterpret_cast<const char*>(&timeoutMs), sizeof(timeoutMs)) == SOCKET_ERROR ||
            ::setsockopt(client, SOL_SOCKET, SO_SNDTIMEO,
                         reinterpret_cast<const char*>(&timeoutMs), sizeof(timeoutMs)) == SOCKET_ERROR) {
            std::fprintf(stderr, "connection timeout configuration failed (Winsock %d)\n",
                         WSAGetLastError());
            closesocket(client);
            continue;
        }
        const auto deadline = std::chrono::steady_clock::now() +
                              std::chrono::milliseconds(timeoutMs);
        std::string request;
        hcs::rest::RequestFrame frame;
        char chunk[4096];
        while (std::chrono::steady_clock::now() < deadline) {
            const int read = ::recv(client, chunk, sizeof(chunk), 0);
            if (read <= 0) {
                break;
            }
            request.append(chunk, static_cast<size_t>(read));
            frame = hcs::rest::parseRequestFrame(request);
            if (frame.status != hcs::rest::FrameStatus::incomplete) {
                break;
            }
        }

        const std::string answer = hcs::rest::respondToFrame(frame, config, &limiter);
        sendAnswer(client, answer);
        closesocket(client);
    }

    g_stop = 1;
    if (discoveryWorker.joinable()) {
        discoveryWorker.join();
    }
    if (discoverySocket != INVALID_SOCKET) {
        closesocket(discoverySocket);
    }
    closesocket(listener);
    WSACleanup();
    hcsShutdown();
    return 0;
}
