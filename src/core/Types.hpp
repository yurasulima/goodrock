#pragma once

#include <array>
#include <cstdint>

namespace gc::core {

    struct Vec3 {
        float x{}, y{}, z{};
    };

    struct BlockPos {
        int x, y, z;

        bool operator==(const BlockPos&) const = default;
    };

    // UUID bytes in the usual text order (as printed)
    using Uuid = std::array<std::uint8_t, 16>;
}  // namespace gc::core
