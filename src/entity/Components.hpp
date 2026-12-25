#pragma once

#include <cstdint>

namespace gc::entity {

    struct Player {};  // мітка: ця сутність гравець
    struct Position { float x, y, z; };
    struct Velocity { float x, y, z; };
    struct NetworkActor {
        std::uint64_t runtimeId;
    };
    struct Wander {
        float timeLeft;      // секунд до зміни напрямку
        std::uint32_t seed;  // власний генератор кожного моба, не 0
    };
    // предмет, що лежить на землі
    struct DroppedItem {
        std::int16_t id;
        std::uint8_t count;
        float age = 0.f;    // секунд від появи
        bool moved = true;  // чи зрушив за останній тік
    };
}
