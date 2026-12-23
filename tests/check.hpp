#pragma once
// Tiny dependency-free test helpers shared by every test executable.

#include "bank/money.hpp"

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
