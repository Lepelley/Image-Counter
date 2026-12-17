#include "test_framework.h"
#include <cstring>

namespace testing {

int runAll(int argc, char** argv) {
    const char* filter = nullptr;
    for (int i = 1; i < argc; ++i) {
        if (std::strncmp(argv[i], "--filter=", 9) == 0) {
            filter = argv[i] + 9;
        }
    }

    int passed = 0, failed = 0, skippedCount = 0;

    std::printf("\n=== ImageCounter - suite de tests ===\n");
    std::printf("%zu test(s) enregistre(s)\n\n", registry().size());

    for (auto& tc : registry()) {
        if (filter && std::strstr(tc.name, filter) == nullptr) {
            continue;
        }
        std::printf("  [ RUN  ] %s\n", tc.name);

        int before = failureCount();
        skipped() = false;

        try {
            tc.fn();
        } catch (const std::exception& e) {
            reportFailure(tc.file, 0,
                          std::string("exception : ") + e.what());
        } catch (...) {
            reportFailure(tc.file, 0, "exception inconnue");
        }

        if (failureCount() > before) {
            std::printf("  [ FAIL ] %s\n", tc.name);
            failed++;
        } else if (skipped()) {
            std::printf("  [ SKIP ] %s\n", tc.name);
            skippedCount++;
        } else {
            std::printf("  [  OK  ] %s\n", tc.name);
            passed++;
        }
    }

    std::printf("\n-------------------------------------\n");
    std::printf("Reussis : %d | Echecs : %d | Ignores : %d\n",
                passed, failed, skippedCount);
    std::printf("-------------------------------------\n\n");

    return failed == 0 ? 0 : 1;
}

} // namespace testing

int main(int argc, char** argv) {
    return testing::runAll(argc, argv);
}
