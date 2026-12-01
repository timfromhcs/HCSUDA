#pragma once

#include "hcsuda/hcsuda.h"

#include <chrono>
#include <condition_variable>
#include <functional>
#include <list>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

namespace hcs::service {

constexpr size_t kMaxTranslationJobs = 16;
constexpr size_t kMaxTranslationJobBytes = 64u << 10;

enum class TranslationJobState { queued, running, cancelling, cancelled, succeeded, failed };
enum class SubmitTranslationJob { accepted, invalidSource, full };
enum class CancelTranslationJob { accepted, notFound, terminal };

struct TranslationJobSnapshot {
    uint64_t id = 0;
    TranslationJobState state = TranslationJobState::queued;
    size_t inputBytes = 0;
    int64_t createdAtMs = 0;
    int64_t updatedAtMs = 0;
    hcsResult result = HCS_SUCCESS;
    std::string report;
};

class TranslationJobs {
public:
    using Scanner = std::function<hcsResult(const std::string&, std::string*)>;

    TranslationJobs();
    explicit TranslationJobs(Scanner scanner);
    ~TranslationJobs();

    SubmitTranslationJob submit(std::string source, uint64_t& id);
    std::optional<TranslationJobSnapshot> get(uint64_t id) const;
    CancelTranslationJob cancel(uint64_t id);

private:
    struct Entry {
        TranslationJobSnapshot snapshot;
        std::string source;
    };

    void run();

    Scanner scanner_;
    mutable std::mutex mutex_;
    std::condition_variable changed_;
    std::list<Entry> entries_;
    uint64_t nextId_ = 1;
    bool stopping_ = false;
    std::thread worker_;
};

const char* translationJobStateName(TranslationJobState state);

} // namespace hcs::service
