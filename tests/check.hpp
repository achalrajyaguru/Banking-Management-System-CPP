#pragma once
// Tiny dependency-free test helpers shared by every test executable.

#include "bank/bank.hpp"

#include <filesystem>
#include <iostream>
#include <string>

namespace test {

inline int failures = 0;

inline std::filesystem::path temp_file(const std::string& name) {
    auto p = std::filesystem::temp_directory_path() / ("bank_tests_" + name);
    std::filesystem::remove(p);
    return p;
}

inline bank::CustomerInfo person(const std::string& first, const std::string& email) {
    return {first, "Tester", email, "+1 555 0100", "1990-06-15", "1 Test Street"};
}

inline bool contains(const std::string& haystack, const std::string& needle) {
    return haystack.find(needle) != std::string::npos;
}

inline int report(const char* suite) {
    if (failures == 0) std::cout << suite << ": all tests passed.\n";
    return failures == 0 ? 0 : 1;
}

}  // namespace test

#define CHECK(cond)                                                                     \
    do {                                                                                \
        if (!(cond)) {                                                                  \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK failed: " #cond "\n";   \
            ++test::failures;                                                           \
        }                                                                               \
    } while (0)

#define CHECK_THROWS(expr)                                                                  \
    do {                                                                                    \
        bool threw = false;                                                                 \
        try {                                                                               \
            expr;                                                                           \
        } catch (const bank::BankError&) {                                                  \
            threw = true;                                                                   \
        }                                                                                   \
        if (!threw) {                                                                       \
            std::cerr << __FILE__ << ":" << __LINE__ << ": expected BankError: " #expr "\n"; \
            ++test::failures;                                                               \
        }                                                                                   \
    } while (0)
