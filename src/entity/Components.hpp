#pragma once

#include <cstdint>
#include <string_view>

namespace gc::entity {

    struct Player {};
    struct Position {
        float x, y, z;
    };
    struct Velocity {
        float x, y, z;
    };
    // моб з'явився сам, а не від мода чи server.json: рахується в лімітах і може зникнути
    struct Natural {
        bool surface;  // надворі чи в печері
    };
    struct NetworkActor {
        std::uint64_t runtimeId;
    };
    // вид моба; назва з entity::MOBS
    struct Mob {
        std::string_view type;
    };
    struct Wander {
        float timeLeft;      // секунд до зміни напрямку
        std::uint32_t seed;  // власний генератор кожного моба, не 0
    };
    struct DroppedItem {
        std::int16_t id;
        std::uint8_t count;
        float age = 0.f;           // секунд від появи
        float pickupAfter = 0.5f;  // з якого віку можна підібрати
        bool moved = true;         // чи зрушив за останній тік
        bool grown = false;        // чи злився з іншим за останній тік
        std::uint16_t damage = 0;
        std::int64_t map = 0;  // як у world::ItemStack
    };
}  // namespace gc::entity
