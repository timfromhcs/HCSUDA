#include "service/translation_jobs.h"

#include "translation/cuda_source/scanner.h"

#include <algorithm>
#include <exception>
#include <utility>

namespace hcs::service {
namespace {

using State = TranslationJobState;

int64_t nowMs()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::system_clock::now().time_since_epoch()).count();
}

bool terminal(State state)
{
    return state == State::cancelled || state == State::succeeded || state == State::failed;
}

hcsResult scan(const std::string& source, std::string* output)
{
    cudascan::Report report;
    const hcsResult result = cudascan::scan(source.data(), source.size(), &report);
    if (result == HCS_SUCCESS) {
        *output = cudascan::toJson(report);
    }
    return result;
}

} // namespace

TranslationJobs::TranslationJobs() : TranslationJobs(scan) {}

TranslationJobs::TranslationJobs(Scanner scanner)
    : scanner_(std::move(scanner)), worker_(&TranslationJobs::run, this)
{
}

TranslationJobs::~TranslationJobs()
{
    {
        std::lock_guard lock(mutex_);
        stopping_ = true;
    }
    changed_.notify_one();
    worker_.join();
}

SubmitTranslationJob TranslationJobs::submit(std::string source, uint64_t& id)
{
    if (source.empty() || source.size() > kMaxTranslationJobBytes) {
        return SubmitTranslationJob::invalidSource;
    }

    std::lock_guard lock(mutex_);
    if (entries_.size() == kMaxTranslationJobs) {
        const auto oldest = std::find_if(entries_.begin(), entries_.end(), [](const Entry& entry) {
            return terminal(entry.snapshot.state);
        });
        if (oldest == entries_.end()) {
            return SubmitTranslationJob::full;
        }
        entries_.erase(oldest);
    }
    Entry entry;
    entry.snapshot.id = nextId_++;
    entry.snapshot.inputBytes = source.size();
    entry.snapshot.createdAtMs = entry.snapshot.updatedAtMs = nowMs();
    entry.source = std::move(source);
    id = entry.snapshot.id;
    entries_.push_back(std::move(entry));
    changed_.notify_one();
    return SubmitTranslationJob::accepted;
}

std::optional<TranslationJobSnapshot> TranslationJobs::get(uint64_t id) const
{
    std::lock_guard lock(mutex_);
    const auto entry = std::find_if(entries_.begin(), entries_.end(), [id](const Entry& candidate) {
        return candidate.snapshot.id == id;
    });
    if (entry == entries_.end()) {
        return std::nullopt;
    }
    return entry->snapshot;
}

CancelTranslationJob TranslationJobs::cancel(uint64_t id)
{
    std::lock_guard lock(mutex_);
    const auto entry = std::find_if(entries_.begin(), entries_.end(), [id](const Entry& candidate) {
        return candidate.snapshot.id == id;
    });
    if (entry == entries_.end()) {
        return CancelTranslationJob::notFound;
    }
    if (terminal(entry->snapshot.state)) {
        return CancelTranslationJob::terminal;
    }
    if (entry->snapshot.state == State::queued) {
        entry->source.clear();
        entry->snapshot.state = State::cancelled;
    } else {
        entry->snapshot.state = State::cancelling;
    }
    entry->snapshot.updatedAtMs = nowMs();
    return CancelTranslationJob::accepted;
}

void TranslationJobs::run()
{
    std::unique_lock lock(mutex_);
    while (!stopping_) {
        const auto next = std::find_if(entries_.begin(), entries_.end(), [](const Entry& entry) {
            return entry.snapshot.state == State::queued;
        });
        if (next == entries_.end()) {
            changed_.wait(lock);
            continue;
        }
        auto source = std::move(next->source);
        next->snapshot.state = State::running;
        next->snapshot.updatedAtMs = nowMs();
        lock.unlock();
        std::string output;
        hcsResult result = HCS_E_INTERNAL;
        try {
            result = scanner_(source, &output);
        } catch (const std::exception&) {
            result = HCS_E_INTERNAL;
        }
        lock.lock();
        if (next->snapshot.state == State::cancelling || stopping_) {
            next->snapshot.state = State::cancelled;
        } else {
            next->snapshot.result = result;
            next->snapshot.state = result == HCS_SUCCESS ? State::succeeded : State::failed;
            next->snapshot.report = std::move(output);
        }
        next->snapshot.updatedAtMs = nowMs();
    }
}

const char* translationJobStateName(TranslationJobState state)
{
    switch (state) {
    case State::queued: return "queued";
    case State::running: return "running";
    case State::cancelling: return "cancelling";
    case State::cancelled: return "cancelled";
    case State::succeeded: return "succeeded";
    case State::failed: return "failed";
    }
    return "failed";
}

} // namespace hcs::service
