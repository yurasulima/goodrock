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
}
