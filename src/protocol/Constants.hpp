#pragma once

#include <cstdint>
#include <string_view>

namespace gc::protocol {

    inline constexpr std::int32_t CHUNK_RADIUS = 4;
    inline constexpr std::string_view GAME_VERSION = "1.26.60";

}  // namespace gc::protocol