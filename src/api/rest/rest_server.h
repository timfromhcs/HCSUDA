#pragma once

#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace hcs::service {
class TranslationJobs;
class DownloadJobs;
}

namespace hcs::rest {

constexpr uint32_t kMaxRequestBytes = 64u << 10;
constexpr uint32_t kRateLimitMaxRequests = 120;
constexpr int kRateLimitWindowSeconds = 10;

/* Fixed-window request counter owned by the server process (not by a connection). */
struct RateLimitState {
    std::chrono::steady_clock::time_point windowStart{};
    uint32_t count = 0;
};

/* Returns false when the window budget is exhausted. A null state means "unlimited",
 * which keeps the pure handleRequest helper usable in tests without shared state. */
bool rateLimitAllows(RateLimitState* state, std::chrono::steady_clock::time_point now);

/* Bounded, in-memory record of the most recent phone frame accepted by
 * POST /api/v1/mobile/vision. Owned by the server process; the REST loop handles one
 * connection at a time, so no additional synchronization is required. */
struct MobileSession {
    bool has_frame = false;
    std::string format;
    uint32_t bytes = 0;
    std::string frame_id;
    std::string label;
    std::string vlm_status;
    std::string vlm_summary;
    std::vector<uint8_t> image_bytes;
};

struct RestConfig {
    uint16_t port = 8710;
    std::string token;
    std::string bindAddress = "127.0.0.1";
    std::string settingsDir; /* empty = %LOCALAPPDATA%\HCSUDA */
    bool experimentalMcpHttp = false;
    /* Opt-in LAN mode. Disabled by default: the server binds loopback only. When enabled, the
     * operator must supply a pairing code so a phone on the LAN can exchange it (once) for the
     * bearer token via POST /api/v1/mobile/pair. */
    bool lanEnabled = false;
    std::string pairingCode; /* 6 digits; required when lanEnabled */
    MobileSession* mobileSession = nullptr;
    service::TranslationJobs* translationJobs = nullptr;
    /* V21-005: bounded model download jobs (owned by the bridge process). */
    service::DownloadJobs* downloadJobs = nullptr;
};

enum class FrameStatus { incomplete, complete, invalid, tooLarge };

struct RequestFrame {
    FrameStatus status = FrameStatus::incomplete;
    std::string_view method;
    std::string_view target;
    std::string_view headers;
    std::string_view body;
    std::string_view host;
};

/* Views reference the caller's input buffer. One HTTP/1.x request per connection. */
RequestFrame parseRequestFrame(std::string_view bytes);
std::string respondToFrame(const RequestFrame& frame, const RestConfig& config,
                           RateLimitState* limiter);

/* Cryptographically random per-process token (hex, 64 chars). Never a hardcoded default. */
std::string generateToken();

/* Constant-time comparison for equal-length inputs. */
bool constantTimeEquals(const std::string& a, const std::string& b);

/* Scoped bearer tokens: "role:secret" with read=0, inference=1, admin=2.
 * A plain token keeps the legacy admin role. -1 means invalid credentials. */
int tokenRoleRank(const std::string& authorization, const std::string& expected);

/* Returns a complete HTTP/1.1 response. Pure and independently testable; the socket layer
 * only reads a bounded request and writes the returned bytes. */
std::string handleRequest(const std::string& method, const std::string& target,
                          const std::string& headers, const std::string& body,
                          const RestConfig& config, RateLimitState* limiter = nullptr);

} // namespace hcs::rest
