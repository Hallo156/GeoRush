// Minimal zero-dependency unit-test framework (after ProjektZ's tests/Test.h).
//
//   TEST(my_thing_does_x) { CHECK(1 + 1 == 2); CHECK_EQ(foo(), 3); }
//
// Tests register themselves; TestMain.cpp runs them (--filter, --verbose).
#pragma once
#include <cmath>
#include <cstdio>
#include <string>
#include <type_traits>
#include <vector>

template <class T>
inline void CheckFmt(char* out, size_t cap, const T& v)
{
    if constexpr (std::is_same<T, bool>::value) std::snprintf(out, cap, v ? "true" : "false");
    else if constexpr (std::is_floating_point<T>::value) std::snprintf(out, cap, "%g", (double)v);
    else if constexpr (std::is_same<T, std::string>::value) std::snprintf(out, cap, "\"%s\"", v.c_str());
    else if constexpr (std::is_same<T, const char*>::value || std::is_same<T, char*>::value)
        std::snprintf(out, cap, "\"%s\"", v ? v : "(null)");
    else if constexpr (std::is_enum<T>::value || std::is_integral<T>::value) std::snprintf(out, cap, "%lld", (long long)v);
    else std::snprintf(out, cap, "?");
}

struct TestCase { const char* name; void (*fn)(); const char* file; };

inline std::vector<TestCase>& AllTests() { static std::vector<TestCase> v; return v; }
inline int& Failures() { static int f = 0; return f; }

struct TestReg
{
    TestReg(const char* n, void (*f)(), const char* file) { AllTests().push_back({n, f, file}); }
};

#define TEST(name)                                         \
    static void name();                                    \
    static TestReg test_reg_##name(#name, name, __FILE__); \
    static void name()

#define CHECK(cond)                                                                     \
    do { if (!(cond)) { ++Failures();                                                   \
        std::printf("    [FAIL] %s:%d  CHECK(%s)\n", __FILE__, __LINE__, #cond); } }    \
    while (0)

#define CHECK_EQ(a, b)                                                                  \
    do { auto _a = (a); auto _b = (b); if (!(_a == _b)) { ++Failures();                 \
        char _sa[256], _sb[256];                                                        \
        CheckFmt(_sa, sizeof _sa, _a); CheckFmt(_sb, sizeof _sb, _b);                   \
        std::printf("    [FAIL] %s:%d  CHECK_EQ(%s, %s)  got %s vs %s\n",               \
                    __FILE__, __LINE__, #a, #b, _sa, _sb); } }                          \
    while (0)

// Where the tests find data/ and tests/: the build passes the repo root.
#ifndef GEORUSH_ROOT
#define GEORUSH_ROOT "."
#endif
inline std::string RepoPath(const char* rel) { return std::string(GEORUSH_ROOT) + "/" + rel; }
