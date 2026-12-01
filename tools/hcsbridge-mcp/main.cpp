/*
 * HCSBridge MCP server — stdio transport.
 *
 * Only valid JSON-RPC messages are written to stdout. All diagnostics go to stderr.
 * The tool set is deliberately read-only and contains no shell, file-read or download tool.
 */

#include "api/mcp/mcp_server.h"

#include <cstdio>
#include <iostream>
#include <limits>
#include <string>
#include <string_view>
#include <vector>

int main(int argc, char** argv)
{
    const bool experimentalModern = argc == 2 &&
                                    std::string_view(argv[1]) == "--experimental-mcp-2026";
    if (argc != 1 && !experimentalModern) {
        std::fprintf(stderr, "usage: hcsbridge-mcp [--experimental-mcp-2026]\n");
        return 2;
    }
    const hcsResult init = hcsInit(nullptr);
    if (init != HCS_SUCCESS) {
        std::fprintf(stderr, "hcsInit failed: %s\n", hcsResultString(init));
    }

    // One extra byte detects oversize input, while the other accommodates
    // getline's trailing NUL. The parser sees the product's existing byte limit.
    std::vector<char> buffer(hcs::mcp::kMaxMessageBytes + 2);
    const auto capacity = static_cast<std::streamsize>(buffer.size());
    while (std::cin.getline(buffer.data(), capacity) || std::cin.gcount() != 0) {
        if (std::cin.bad()) {
            break;
        }
        size_t size = static_cast<size_t>(std::cin.gcount());
        if (std::cin.fail() && !std::cin.eof()) {
            // Discard the rest of this oversized frame before reading another one.
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        } else {
            if (!std::cin.eof()) {
                --size; // getline counts a consumed delimiter without storing it.
            }
            if (size != 0 && buffer[size - 1] == '\r') {
                --size;
            }
        }
        const std::string answer = hcs::mcp::handle(std::string(buffer.data(), size),
                                                    experimentalModern);
        if (!answer.empty()) {
            std::cout << answer << '\n';
            std::cout.flush();
        }
    }

    if (init == HCS_SUCCESS) {
        hcsShutdown();
    }
    return 0;
}
