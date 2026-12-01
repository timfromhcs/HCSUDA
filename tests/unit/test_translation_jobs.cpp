#include "test_framework.h"

#include "service/translation_jobs.h"

#include <chrono>
#include <future>
#include <thread>

HCS_TEST(translation_jobs_bound_the_queue_and_cancel_queued_and_running_work)
{
    using namespace hcs::service;
    using namespace std::chrono_literals;

    std::promise<void> running;
    std::promise<void> finish;
    auto runningSignal = running.get_future();
    auto finishSignal = finish.get_future().share();
    TranslationJobs jobs([&](const std::string& source, std::string* output) {
        if (source == "hold") {
            running.set_value();
            if (finishSignal.wait_for(2s) != std::future_status::ready) {
                return HCS_E_TIMEOUT;
            }
        }
        *output = "{\"complete\":true}";
        return HCS_SUCCESS;
    });

    uint64_t active = 0;
    CHECK_EQ(jobs.submit("", active), SubmitTranslationJob::invalidSource);
    CHECK_EQ(jobs.submit("hold", active), SubmitTranslationJob::accepted);
    CHECK_EQ(runningSignal.wait_for(1s), std::future_status::ready);

    uint64_t queued = 0;
    CHECK_EQ(jobs.submit("queued", queued), SubmitTranslationJob::accepted);
    uint64_t extra = 0;
    for (size_t i = 2; i < kMaxTranslationJobs; ++i) {
        CHECK_EQ(jobs.submit("fill", extra), SubmitTranslationJob::accepted);
    }
    CHECK_EQ(jobs.submit("overflow", extra), SubmitTranslationJob::full);
    CHECK_EQ(jobs.cancel(queued), CancelTranslationJob::accepted);
    CHECK_EQ(jobs.get(queued)->state, TranslationJobState::cancelled);
    CHECK_EQ(jobs.submit("replacement", extra), SubmitTranslationJob::accepted);
    CHECK(!jobs.get(queued));

    CHECK_EQ(jobs.cancel(active), CancelTranslationJob::accepted);
    CHECK_EQ(jobs.get(active)->state, TranslationJobState::cancelling);
    finish.set_value();
    const auto deadline = std::chrono::steady_clock::now() + 1s;
    while (jobs.get(active)->state == TranslationJobState::cancelling &&
           std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(1ms);
    }
    CHECK_EQ(jobs.get(active)->state, TranslationJobState::cancelled);
    CHECK(jobs.get(active)->report.empty());
    CHECK_EQ(jobs.cancel(active), CancelTranslationJob::terminal);
    CHECK_EQ(jobs.cancel(queued), CancelTranslationJob::notFound);
}
