#pragma once
#include <iostream>

inline int failures = 0;

#define CHECK(condition)                                                              \
    do {                                                                              \
        if (!(condition)) {                                                           \
            std::cerr << __FILE__ << ":" << __LINE__ << ": failed: " #condition "\n"; \
            ++failures;                                                               \
        }                                                                             \
    } while (false)

inline int Finish() {
    std::cout << (failures == 0 ? "All tests passed.\n" : "Some tests failed.\n");
    return failures == 0 ? 0 : 1;
}
