#pragma once

#include "hcsuda/hcsuda.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <filesystem>
#include <list>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace hcs::service {

/* V21-005: bounded model download jobs (one concurrent download, bounded
 * queue). Downloads run in a worker thread that shells out to the pinned
 * Python helper scripts/hcs_hf_download.py (argument array, never shell),
 * which streams to <modelDir>/<target>.part and atomically renames after the
 * SHA-256 matches the HuggingFace LFS metadata. The runtime cap applies: the
 * caller passes the configured model dir; paths are validated against it. */

constexpr size_t kMaxDownloadJobs = 8;
constexpr uint64_t kMaxDownloadBytes = 200ull << 30; /* 200 GiB safety bound */

enum class DownloadJobState { queued, running, cancelling, cancelled, succeeded, failed };
enum class SubmitDownloadJob { accepted, invalidRequest, full };
enum class CancelDownloadJob { accepted, notFound, terminal };

struct DownloadJobSnapshot {
    uint64_t id = 0;
    DownloadJobState state = DownloadJobState::queued;
    std::string repo;
    std::string file;
    std::string revision = "main"; /* pinned HF revision, never implicit main */
    std::string expected_sha256;    /* optional 64-hex digest from HF LFS metadata */
    std::string target_path;      /* final path inside the model dir */
    uint64_t expected_bytes = 0;  /* from HF metadata; 0 = unknown */
    uint64_t received_bytes = 0;  /* helper progress (polled line) */
    double progress = 0.0;        /* 0..1, 0 when unknown */
    int64_t createdAtMs = 0;
    int64_t updatedAtMs = 0;
    hcsResult result = HCS_SUCCESS;
    std::string error;            /* structured failure reason */
};

class DownloadJobs {
public:
    struct StartConfig {
        std::string pythonExe;
        std::string helperScript;   /* scripts/hcs_hf_download.py */
        std::string modelDir;       /* configured model directory (validated) */
        std::string hfToken;        /* optional; only used for gated repos */
    };

    DownloadJobs();
    ~DownloadJobs();

    void configure(const StartConfig& config);
    SubmitDownloadJob submit(const std::string& repo, const std::string& file,
                             uint64_t expectedBytes, bool confirm,
                             const std::string& hfToken, const std::string& revision,
                             const std::string& sha256, uint64_t& id);
    std::optional<DownloadJobSnapshot> get(uint64_t id) const;
    CancelDownloadJob cancel(uint64_t id);

private:
    struct Entry {
        DownloadJobSnapshot snapshot;
        /* Shared so the list Entry stays copyable/movable (std::list needs it
           during internal reorders); the worker reads through the pointer. */
        std::shared_ptr<std::atomic<bool>> cancelFlag{
            std::make_shared<std::atomic<bool>>(false)};
        std::string hfToken;
    };

    void run();
    void tickProgressLocked();

    StartConfig config_;
    mutable std::mutex mutex_;
    std::condition_variable changed_;
    std::list<Entry> entries_;
    uint64_t nextId_ = 1;
    bool stopping_ = false;
    bool hasConfig_ = false;
    std::thread worker_;
};

const char* downloadJobStateName(DownloadJobState state);

} // namespace hcs::service
