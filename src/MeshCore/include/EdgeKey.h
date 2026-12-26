#pragma once
#include <cstdint>
#include <algorithm>

namespace meshcore {
    struct EdgeKey {
        uint32_t v0 = 0;
        uint32_t v1 = 0;

        EdgeKey() = default;
        EdgeKey(uint32_t a, uint32_t b) {
            if (a < b) {
                v0 = a;
                v1 = b;
            }else {
                v0 = b;
                v1 = a;
            }
        }
        bool operator==(const EdgeKey& other) const {
            return v0 == other.v0 && v1 == other.v1;
        }
    };

    struct EdgeKeyHash {
        std::size_t operator()(const EdgeKey& e) const noexcept {
            return (static_cast<std::size_t>(e.v0) << 32) ^ static_cast<std::size_t>(e.v1);
        }
    };
}