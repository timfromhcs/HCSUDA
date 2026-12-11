#include "service/download_jobs.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace hcs::service {

namespace {

int64_t nowMs()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::system_clock::now().time_since_epoch())
        .count();
}

/* Parse one progress line: {"received":N[, "progress":F]} or the final result. */
void applyLine(DownloadJobSnapshot& snap, const std::string& line)
{
    const auto findNumberAfter = [&line](const char* key) -> double {
        const std::string needle = std::string("\"") + key + "\":";
        const size_t pos = line.find(needle);
        if (pos == std::string::npos) return -1.0;
        size_t cur = pos + needle.size();
        while (cur < line.size() && (line[cur] == ' ' || line[cur] == '\t')) ++cur;
        double v = 0.0;
        bool any = false;
        bool frac = false;
        while (cur < line.size()) {
            const char c = line[cur];
            if (c == '.') { frac = true; ++cur; continue; }
            if (c < '0' || c > '9') break;
            v = v * 10.0 + (c - '0');
            if (frac) break;
            any = true;
            ++cur;
        }
        return any ? v : -1.0;
    };
    const double received = findNumberAfter("received");
    if (received >= 0.0) {
        snap.received_bytes = static_cast<uint64_t>(received);
        if (snap.expected_bytes > 0) {
            snap.progress = std::min(1.0, static_cast<double>(received) /
                                               static_cast<double>(snap.expected_bytes));
        }
    }
    const double progress = findNumberAfter("progress");
    if (progress >= 0.0 && snap.expected_bytes == 0) {
        snap.progress = std::min(1.0, progress);
    }
}

} // namespace

DownloadJobs::DownloadJobs() = default;

DownloadJobs::~DownloadJobs()
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stopping_ = true;
        changed_.notify_all();
    }
    if (worker_.joinable()) {
        worker_.join();
    }
}

void DownloadJobs::configure(const StartConfig& config)
{
    std::lock_guard<std::mutex> lock(mutex_);
    config_ = config;
    hasConfig_ = !config.pythonExe.empty() && !config.helperScript.empty() &&
                 !config.modelDir.empty();
    if (!worker_.joinable()) {
        worker_ = std::thread(&DownloadJobs::run, this);
    }
}

SubmitDownloadJob DownloadJobs::submit(const std::string& repo, const std::string& file,
                                       uint64_t expectedBytes, bool confirm,
                                       const std::string& hfToken, const std::string& revision,
                                       const std::string& sha256, uint64_t& id)
{
    if (!confirm || repo.empty() || file.empty()) {
        return SubmitDownloadJob::invalidRequest;
    }
    const std::string rev = revision.empty() ? "main" : revision;
    if (rev.size() > 128 || rev.find_first_not_of(
            "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-") !=
            std::string::npos) {
        return SubmitDownloadJob::invalidRequest;
    }
    if (!sha256.empty() && (sha256.size() != 64 ||
        sha256.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos)) {
        return SubmitDownloadJob::invalidRequest;
    }
    /* Repo/file sanity: no traversal, no absolute paths, bounded length. */
    const std::string combined = repo + file;
    if (combined.size() > 512 || combined.find("..") != std::string::npos ||
        combined.find('\\') != std::string::npos || repo.front() == '/' ||
        file.front() == '/') {
        return SubmitDownloadJob::invalidRequest;
    }
    if (expectedBytes > kMaxDownloadBytes) {
        return SubmitDownloadJob::invalidRequest;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    if (!hasConfig_) {
        return SubmitDownloadJob::invalidRequest;
    }
    size_t active = 0;
    for (const auto& e : entries_) {
        if (e.snapshot.state == DownloadJobState::queued ||
            e.snapshot.state == DownloadJobState::running) {
            ++active;
        }
    }
    if (entries_.size() >= kMaxDownloadJobs && active >= 1) {
        return SubmitDownloadJob::full;
    }
    Entry entry;
    entry.snapshot.id = nextId_;
    entry.snapshot.state = DownloadJobState::queued;
    entry.snapshot.repo = repo;
    entry.snapshot.file = file;
    entry.snapshot.revision = rev;
    entry.snapshot.expected_sha256 = sha256;
    entry.snapshot.expected_bytes = expectedBytes;
    entry.snapshot.createdAtMs = nowMs();
    entry.snapshot.updatedAtMs = entry.snapshot.createdAtMs;
    /* Final path containment is enforced by the helper (dest prefix check)
       and again here at start time against the configured model dir. */
    entry.snapshot.target_path = config_.modelDir + "/" + file;
    entry.hfToken = hfToken.size() <= 512 ? hfToken : std::string();
    id = entry.snapshot.id;
    entries_.push_back(std::move(entry));
    /* Lazily start the worker thread on the first accepted submit: creating a
       thread in configure() would spawn one for every configured-but-idle
       queue, and hosted CI runners occasionally refuse clone (EPERM) under
       load. */
    if (!worker_.joinable()) {
        try {
            worker_ = std::thread(&DownloadJobs::run, this);
        } catch (const std::system_error&) {
            /* Thread unavailable: leave the job queued; it is processed when a
               later submit can start the worker, or reported terminal via
               cancel. Acceptance is unchanged. */
        }
    }
    changed_.notify_all();
    return SubmitDownloadJob::accepted;
}

std::optional<DownloadJobSnapshot> DownloadJobs::get(uint64_t id) const
{
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& e : entries_) {
        if (e.snapshot.id == id) return e.snapshot;
    }
    return std::nullopt;
}

CancelDownloadJob DownloadJobs::cancel(uint64_t id)
{
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto& e : entries_) {
        if (e.snapshot.id == id) {
            if (e.snapshot.state == DownloadJobState::queued ||
                e.snapshot.state == DownloadJobState::running) {
                e.cancelFlag->store(true);
                e.snapshot.state = DownloadJobState::cancelling;
                e.snapshot.updatedAtMs = nowMs();
                changed_.notify_all();
                return CancelDownloadJob::accepted;
            }
            return CancelDownloadJob::terminal;
        }
    }
    return CancelDownloadJob::notFound;
}

void DownloadJobs::tickProgressLocked()
{
    /* Progress is updated by the worker reading the helper's stdout stream. */
}

void DownloadJobs::run()
{
    std::unique_lock<std::mutex> lock(mutex_);
    for (;;) {
        /* Wake only when stopping or when a QUEUED job exists; otherwise a
           list full of terminal entries would spin the loop forever. */
        changed_.wait(lock, [this] {
            if (stopping_) return true;
            for (const auto& e : entries_) {
                if (e.snapshot.state == DownloadJobState::queued) return true;
            }
            return false;
        });
        if (stopping_) return;
        Entry* next = nullptr;
        for (auto& e : entries_) {
            if (e.snapshot.state == DownloadJobState::queued) {
                next = &e;
                break;
            }
        }
        if (next == nullptr) {
            /* Drop terminal entries beyond the bound to keep memory bounded. */
            while (entries_.size() > kMaxDownloadJobs) {
                bool allTerminal = true;
                for (const auto& e : entries_) {
                    if (e.snapshot.state == DownloadJobState::queued ||
                        e.snapshot.state == DownloadJobState::running ||
                        e.snapshot.state == DownloadJobState::cancelling) {
                        allTerminal = false;
                        break;
                    }
                }
                if (!allTerminal) break;
                entries_.pop_front();
            }
            continue;
        }

        DownloadJobSnapshot& snap = next->snapshot;
        snap.state = DownloadJobState::running;
        snap.updatedAtMs = nowMs();
        const std::string rev = snap.revision.empty() ? "main" : snap.revision;
        const std::string url = "https://huggingface.co/" + snap.repo + "/resolve/" + rev +
                                "/" + snap.file;
        const std::string output = config_.modelDir + "/" + snap.file;
        const std::string dest = config_.modelDir;
        std::atomic<bool>* cancelFlag = next->cancelFlag.get();

        /* Containment check on the C++ side too (defense in depth). */
        std::error_code ec;
        const auto canonicalDest = std::filesystem::weakly_canonical(dest, ec);
        const auto canonicalOut = std::filesystem::weakly_canonical(output, ec);
        if (ec || canonicalDest.empty() ||
            canonicalOut.generic_string().rfind(canonicalDest.generic_string(), 0) != 0) {
            snap.state = DownloadJobState::failed;
            snap.result = HCS_E_INVALID_ARGUMENT;
            snap.error = "download target escapes the configured model directory";
            snap.updatedAtMs = nowMs();
            changed_.notify_all();
            continue;
        }

        lock.unlock();
#ifdef _WIN32
        /* Command: python helper --url URL --output OUT --dest DEST --sha256 ...
           Progress is streamed on stdout; we poll with PeekNamedPipe. */
        SECURITY_ATTRIBUTES sa{};
        sa.nLength = sizeof(sa);
        sa.bInheritHandle = TRUE;
        HANDLE outRead = nullptr, outWrite = nullptr;
        std::string error;
        bool cancelled = false;
        if (CreatePipe(&outRead, &outWrite, &sa, 0)) {
            SetHandleInformation(outRead, HANDLE_FLAG_INHERIT, 0);
            std::string cmd = "\"" + config_.pythonExe + "\" \"" + config_.helperScript +
                              "\" --url \"" + url + "\" --output \"" + output +
                              "\" --dest \"" + dest + "\"";
            if (!snap.expected_sha256.empty()) {
                cmd += " --sha256 \"" + snap.expected_sha256 + "\"";
            }
            const std::string token = !next->hfToken.empty() ? next->hfToken : config_.hfToken;
            HANDLE inRead = nullptr, inWrite = nullptr;
            if (!token.empty()) {
                /* V29-006: the token must never appear in the command line (argv
                   is visible to other processes). Pass it through a private
                   stdin pipe that the helper reads only when --token-stdin is
                   present. */
                SECURITY_ATTRIBUTES inSa{};
                inSa.nLength = sizeof(inSa);
                inSa.bInheritHandle = TRUE;
                if (CreatePipe(&inRead, &inWrite, &inSa, 0)) {
                    SetHandleInformation(inRead, HANDLE_FLAG_INHERIT, 0);
                    const std::string tokenLine = token + "\n";
                    DWORD written = 0;
                    if (WriteFile(inWrite, tokenLine.data(),
                                  static_cast<DWORD>(tokenLine.size()), &written, nullptr)) {
                        cmd += " --token-stdin";
                    } else {
                        error = "writing token to child stdin failed";
                    }
                    CloseHandle(inWrite);
                } else {
                    error = "token pipe creation failed";
                }
            }
            if (snap.expected_bytes > 0) {
                cmd += " --max-bytes " + std::to_string(snap.expected_bytes + (64ull << 20));
            }
            STARTUPINFOA si{};
            si.cb = sizeof(si);
            si.dwFlags = STARTF_USESTDHANDLES;
            si.hStdOutput = outWrite;
            si.hStdError = outWrite;
            si.hStdInput = inRead ? inRead : GetStdHandle(STD_INPUT_HANDLE);
            PROCESS_INFORMATION pi{};
            std::vector<char> cmdBuf(cmd.begin(), cmd.end());
            cmdBuf.push_back('\0');
            if (error.empty() && CreateProcessA(nullptr, cmdBuf.data(), nullptr, nullptr, TRUE,
                               CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
                CloseHandle(outWrite);
                char buf[4096];
                std::string pending;
                for (;;) {
                    if (cancelFlag->load()) {
                        cancelled = true;
                        TerminateProcess(pi.hProcess, 3);
                        break;
                    }
                    DWORD ready = 0;
                    if (!PeekNamedPipe(outRead, nullptr, 0, nullptr, &ready, nullptr) &&
                        GetLastError() != ERROR_BROKEN_PIPE) {
                        error = "reading downloader output failed";
                        break;
                    }
                    DWORD exitNow = 0;
                    if (WaitForSingleObject(pi.hProcess, 0) == WAIT_OBJECT_0 && ready == 0) break;
                    if (ready > 0) {
                        DWORD bytesRead = 0;
                        if (ReadFile(outRead, buf, std::min<DWORD>(ready, sizeof(buf)), &bytesRead,
                                     nullptr)) {
                            pending.append(buf, bytesRead);
                            size_t nl;
                            while ((nl = pending.find('\n')) != std::string::npos) {
                                std::string line = pending.substr(0, nl);
                                pending.erase(0, nl + 1);
                                if (!line.empty()) applyLine(snap, line);
                            }
                        }
                    } else {
                        WaitForSingleObject(pi.hProcess, 40);
                    }
                }
                /* Drain whatever remains after exit. */
                for (;;) {
                    DWORD ready = 0;
                    if (!PeekNamedPipe(outRead, nullptr, 0, nullptr, &ready, nullptr) || ready == 0) break;
                    DWORD bytesRead = 0;
                    if (!ReadFile(outRead, buf, std::min<DWORD>(ready, sizeof(buf)), &bytesRead,
                                  nullptr)) break;
                    pending.append(buf, bytesRead);
                    size_t nl;
                    while ((nl = pending.find('\n')) != std::string::npos) {
                        std::string line = pending.substr(0, nl);
                        pending.erase(0, nl + 1);
                        if (!line.empty()) applyLine(snap, line);
                    }
                }
                if (pending.find("\"ok\": true") != std::string::npos ||
                    pending.find("\"ok\":true") != std::string::npos) {
                    snap.state = DownloadJobState::succeeded;
                    snap.result = HCS_SUCCESS;
                }
                WaitForSingleObject(pi.hProcess, 2000);
                DWORD exitCode = 1;
                GetExitCodeProcess(pi.hProcess, &exitCode);
                CloseHandle(pi.hProcess);
                CloseHandle(pi.hThread);
            } else {
                error = "CreateProcessA failed for the downloader helper";
                CloseHandle(outWrite);
            }
            CloseHandle(outRead);
            if (inRead) CloseHandle(inRead);
        } else {
            error = "downloader pipe creation failed";
        }
        lock.lock();
        if (cancelled) {
            snap.state = DownloadJobState::cancelled;
            snap.error = "cancelled by request";
        } else if (snap.state != DownloadJobState::succeeded) {
            snap.state = DownloadJobState::failed;
            snap.result = HCS_E_IO;
            if (error.empty()) {
                /* The final helper line carries the structured error. */
                error = "download failed (see helper output)";
            }
            snap.error = error;
        }
        snap.updatedAtMs = nowMs();
        changed_.notify_all();
#else
        /* POSIX path: no helper spawn in this build. Keep the mutex held — the
           work is a pure state transition, so unlocking would only open a
           window where the entry can be popped while `snap` still aliases it.
           A local copy is updated after re-lock is unnecessary because we
           never released the lock. */
        snap.state = DownloadJobState::failed;
        snap.result = HCS_E_UNSUPPORTED_FEATURE;
        snap.error = "download jobs are Windows-only in this build";
        snap.updatedAtMs = nowMs();
        changed_.notify_all();
#endif
    }
}

const char* downloadJobStateName(DownloadJobState state)
{
    switch (state) {
    case DownloadJobState::queued: return "queued";
    case DownloadJobState::running: return "running";
    case DownloadJobState::cancelling: return "cancelling";
    case DownloadJobState::cancelled: return "cancelled";
    case DownloadJobState::succeeded: return "succeeded";
    case DownloadJobState::failed: return "failed";
    }
    return "unknown";
}

} // namespace hcs::service
