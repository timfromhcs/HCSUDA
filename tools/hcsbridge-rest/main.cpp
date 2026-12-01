/*
 * HCSBridge REST — local-only HTTP service.
 *
 * Binds to 127.0.0.1 only. No remote binding option exists in V1. A random bearer token is
 * generated per process and printed to stderr, never to stdout or a log file in the repo.
 * Requires a running HCS runtime; all responses come from real API queries.
 */

#include "api/rest/rest_server.h"
#include "core/internal.h"
#include "hcsuda/hcsuda.h"
#include "service/settings.h"
#include "service/translation_jobs.h"

#include <winsock2.h>
#include <ws2tcpip.h>

#include <csignal>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <exception>
#include <filesystem>
#include <memory>
#include <string>

namespace {

volatile sig_atomic_t g_stop = 0;

void onSignal(int) { g_stop = 1; }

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

} // namespace

int main(int argc, char** argv)
{
    hcs::rest::RestConfig config;
    bool experimentalJobs = false;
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
        } else if (std::strcmp(argv[i], "--help") == 0) {
            std::printf("usage: hcsbridge-rest [--port N] [--token 64-hex] [--experimental-mcp-http]"
                        " [--experimental-jobs]\n");
            return 0;
        }
    }
    if (config.token.empty()) {
        config.token = hcs::rest::generateToken();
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
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK); /* 127.0.0.1: no remote binding */
    if (::bind(listener, reinterpret_cast<sockaddr*>(&address), sizeof(address)) ==
            SOCKET_ERROR ||
        ::listen(listener, 8) == SOCKET_ERROR) {
        std::fprintf(stderr, "bind/listen failed on 127.0.0.1:%u\n", config.port);
        closesocket(listener);
        WSACleanup();
        hcsShutdown();
        return 1;
    }

    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);
    std::fprintf(stderr, "hcsbridge-rest listening on http://127.0.0.1:%u (local only)\n",
                 config.port);
    std::fprintf(stderr, "bearer token: %s\n", config.token.c_str());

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
        sendAll(client, answer);
        closesocket(client);
    }

    closesocket(listener);
    WSACleanup();
    hcsShutdown();
    return 0;
}
