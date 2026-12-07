#include <cstring>

#include "test.h"

int main(int argc, char** argv) {
    const char* filter = argc > 1 ? argv[1] : nullptr;
    int run = 0, failedTests = 0;
    for (const auto& test : rt::test::registry()) {
        if (filter && !std::strstr(test.name, filter)) continue;
        const int before = rt::test::failureCount();
        try {
            test.body();
        } catch (const std::exception& e) {
            rt::test::reportFailure(__FILE__, __LINE__, std::string("unexpected exception: ") + e.what());
        }
        ++run;
        const bool failed = rt::test::failureCount() != before;
        failedTests += failed;
        std::cout << (failed ? "FAIL " : "ok   ") << test.name << "\n";
    }
    std::cout << "\n" << run - failedTests << "/" << run << " tests passed\n";
    return failedTests == 0 && run > 0 ? 0 : 1;
}
