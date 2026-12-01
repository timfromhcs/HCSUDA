#include "test_framework.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace hcstest {

std::vector<TestCase>& registry()
{
    static std::vector<TestCase> tests;
    return tests;
}

int g_failures = 0;
const char* g_currentTest = "<none>";
static bool g_testSkipped = false;

void reportFailure(const char* file, int line, const char* expr, const std::string& detail)
{
    ++g_failures;
    std::printf("FAIL %s\n  %s:%d: %s%s%s\n", g_currentTest, file, line, expr,
                detail.empty() ? "" : " | ", detail.c_str());
}

void reportSkip(const char* reason)
{
    g_testSkipped = true;
    std::printf("SKIP %s: %s\n", g_currentTest, reason);
}

} // namespace hcstest

int main(int argc, char** argv)
{
    const char* filter = nullptr;
    bool listOnly = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--list") == 0) {
            listOnly = true;
        } else if (std::strcmp(argv[i], "--filter") == 0 && i + 1 < argc) {
            filter = argv[++i];
        }
    }

    auto& tests = hcstest::registry();
    if (listOnly) {
        for (const auto& test : tests) {
            std::printf("%s\n", test.name);
        }
        return 0;
    }

    std::printf("HCSUDA unit tests: %zu registered\n", tests.size());
    int passed = 0;
    int skipped = 0;
    int failed = 0;
    for (const auto& test : tests) {
        if (filter && std::strstr(test.name, filter) == nullptr) {
            continue;
        }
        hcstest::g_currentTest = test.name;
        hcstest::g_testSkipped = false;
        const int before = hcstest::g_failures;
        std::printf("RUN  %s\n", test.name);
        std::fflush(stdout);
        test.fn();
        if (hcstest::g_failures > before) {
            ++failed;
        } else if (hcstest::g_testSkipped) {
            ++skipped;
        } else {
            ++passed;
            std::printf("PASS %s\n", test.name);
            std::fflush(stdout);
        }
    }
    std::printf("\n%d tests passed, %d skipped, %d failed (%d selected)\n",
                passed, skipped, failed, passed + skipped + failed);
    return failed == 0 ? 0 : 1;
}
