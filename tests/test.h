#pragma once
// A deliberately tiny unit-test framework, so the project has no external
// dependencies. Usage:
//
//   TEST(sphere_is_hit_head_on) {
//       CHECK(hit.has_value());
//       CHECK_NEAR(*hit, 4.0, 1e-9);
//   }
//
// Run all tests with build/raytrace_tests, or only those whose name contains
// a word with build/raytrace_tests sphere

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace rt::test {

struct TestCase {
    const char* name;
    std::function<void()> body;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

inline int& failureCount() {
    static int failures = 0;
    return failures;
}

struct Registrar {
    Registrar(const char* name, std::function<void()> body) { registry().push_back({name, std::move(body)}); }
};

/// Every scene file under input/ (sorted, so test order is stable).
inline std::vector<std::string> sampleScenePaths() {
    std::vector<std::string> paths;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(std::string(RT_SOURCE_DIR) + "/input")) {
        if (entry.is_regular_file() && entry.path().extension() == ".txt") paths.push_back(entry.path().string());
    }
    std::sort(paths.begin(), paths.end());
    return paths;
}

inline void reportFailure(const char* file, int line, const std::string& message) {
    ++failureCount();
    std::cerr << "    " << file << ":" << line << ": " << message << "\n";
}

}  // namespace rt::test

#define RT_CONCAT_INNER(a, b) a##b
#define RT_CONCAT(a, b) RT_CONCAT_INNER(a, b)

#define TEST(name)                                                                     \
    static void RT_CONCAT(test_, name)();                                              \
    static ::rt::test::Registrar RT_CONCAT(registrar_, name)(#name, RT_CONCAT(test_, name)); \
    static void RT_CONCAT(test_, name)()

#define CHECK(condition)                                                               \
    do {                                                                               \
        if (!(condition)) ::rt::test::reportFailure(__FILE__, __LINE__, "CHECK(" #condition ") failed"); \
    } while (0)

#define CHECK_EQ(actual, expected)                                                     \
    do {                                                                               \
        const auto& rt_a_ = (actual);                                                  \
        const auto& rt_e_ = (expected);                                                \
        if (!(rt_a_ == rt_e_)) {                                                       \
            std::ostringstream rt_msg_;                                                \
            rt_msg_ << "CHECK_EQ(" #actual ", " #expected ") failed: " << rt_a_ << " != " << rt_e_; \
            ::rt::test::reportFailure(__FILE__, __LINE__, rt_msg_.str());              \
        }                                                                              \
    } while (0)

#define CHECK_NEAR(actual, expected, tolerance)                                        \
    do {                                                                               \
        const double rt_a_ = (actual);                                                 \
        const double rt_e_ = (expected);                                               \
        if (!(std::fabs(rt_a_ - rt_e_) <= (tolerance))) {                              \
            std::ostringstream rt_msg_;                                                \
            rt_msg_ << "CHECK_NEAR(" #actual ", " #expected ") failed: " << rt_a_      \
                    << " vs " << rt_e_ << " (tolerance " << (tolerance) << ")";        \
            ::rt::test::reportFailure(__FILE__, __LINE__, rt_msg_.str());              \
        }                                                                              \
    } while (0)

#define CHECK_VEC_NEAR(actual, expected, tolerance)                                    \
    do {                                                                               \
        const ::rt::Vec3 rt_va_ = (actual);                                            \
        const ::rt::Vec3 rt_ve_ = (expected);                                          \
        if (!(::rt::length(rt_va_ - rt_ve_) <= (tolerance))) {                         \
            std::ostringstream rt_msg_;                                                \
            rt_msg_ << "CHECK_VEC_NEAR(" #actual ", " #expected ") failed: " << rt_va_ \
                    << " vs " << rt_ve_;                                               \
            ::rt::test::reportFailure(__FILE__, __LINE__, rt_msg_.str());              \
        }                                                                              \
    } while (0)

/// Fails unless `statement` throws an exception of type `type`.
#define CHECK_THROWS(statement, type)                                                  \
    do {                                                                               \
        bool rt_threw_ = false;                                                        \
        try { statement; } catch (const type&) { rt_threw_ = true; }                   \
        if (!rt_threw_) ::rt::test::reportFailure(__FILE__, __LINE__, "expected " #type " from: " #statement); \
    } while (0)
