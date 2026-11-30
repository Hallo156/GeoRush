// Test runner.
//
//   GeoRush.Tests.exe                    every test: failures and the summary
//   GeoRush.Tests.exe --filter json,trace  only tests whose name or file contains one of the pieces
//   GeoRush.Tests.exe --verbose          one line per test, printed before it runs
#include "Test.h"

#include <chrono>
#include <cstring>

int main(int argc, char** argv)
{
    // Unbuffered, so a suite that dies still says which test it died in (with --verbose).
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::vector<std::string> only;
    bool verbose = false;
    for (int a = 1; a < argc; ++a)
    {
        if (!std::strcmp(argv[a], "--verbose")) verbose = true;
        else if (!std::strcmp(argv[a], "--filter") && a + 1 < argc)
        {
            const std::string list = argv[++a];
            for (size_t p = 0; p <= list.size();)
            {
                size_t q = list.find(',', p);
                if (q == std::string::npos) q = list.size();
                if (q > p) only.push_back(list.substr(p, q - p));
                p = q + 1;
            }
        }
        else { std::printf("unknown argument \"%s\"\n", argv[a]); return 2; }
    }
    auto wanted = [&](const TestCase& t) {
        if (only.empty()) return true;
        for (const std::string& n : only)
            if (std::strstr(t.name, n.c_str()) || std::strstr(t.file, n.c_str())) return true;
        return false;
    };
    int total = 0, passed = 0;
    const auto start = std::chrono::steady_clock::now();
    for (const TestCase& t : AllTests())
    {
        if (!wanted(t)) continue;
        ++total;
        if (verbose) std::printf("[ .. ] %s\n", t.name);
        const int before = Failures();
        const auto t0 = std::chrono::steady_clock::now();
        t.fn();
        const double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        if (Failures() == before) ++passed;
        else std::printf("[FAIL] %s (%.1f s)\n", t.name, sec);
    }
    const double all = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    std::printf("\n%d/%d test(s) passed, %d check failure(s), %.1f s.\n", passed, total, Failures(), all);
    return Failures() ? 1 : 0;
}
