#pragma once

#include <cstdint>
#include <array>

namespace gc::core {

    struct Vec3 {
        float x{}, y{}, z{};
    };


    // UUID bytes in the usual text order (as printed)
    using Uuid = std::array<std::uint8_t, 16>;
}