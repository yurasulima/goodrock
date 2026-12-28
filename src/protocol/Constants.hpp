#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace gc::protocol {
    inline constexpr std::uint16_t COMPRESSION_THRESHOLD = 256;
    inline constexpr std::size_t MAX_SEGMENT = 10'000;  // даних в одному повідомленні NetherNet
    inline constexpr std::int32_t CHUNK_RADIUS = 4;
    inline constexpr std::int32_t MAX_VIEW_RADIUS = 30;  // стеля дальності
    // куди показує компас
    inline constexpr std::int32_t SPAWN_X = 8;
    inline constexpr std::int32_t SPAWN_Z = 8;
    inline constexpr std::int32_t WORLD_SPAWN_Y = 16;
    inline constexpr float EYE_HEIGHT = 1.62f;  // від ніг до очей
    inline constexpr int SENT_SUB_CHUNKS = 24;  // y від -64 до 319

    inline constexpr std::size_t MAX_BATCH = 4 * 1024 * 1024;

    inline constexpr std::string_view GAME_VERSION = "1.26.71";
    inline constexpr std::int32_t PROTOCOL_VERSION = 2259;  // спільний для 1.26.70 і 1.26.71

}  // namespace gc::protocol
