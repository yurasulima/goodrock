#pragma once

#include <cstdint>
#include <string_view>
#include <cstddef>
#include <entt/entity/entity.hpp>
#include <vector>
#include "core/Types.hpp"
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
        float yaw = 0.f;  // куди дивиться, у градусах
    };
    struct Health {
        int points;      // 1 це пів серця
        int immune = 0;  // стільки тіків нові удари не рахуються
    };
    // відкинуло ударом: поки не мине час, сам не ходить
    struct Knocked {
        float timeLeft;
    };
    // загинув і падає набік; потім зникне
    struct Dying {
        int ticksLeft;
    };

    struct Burning {
        int ticksLeft;
    };
    // гравець, на якого можна полювати: живий і не у творчості
    struct Prey {};
    // моб женеться за гравцем; поки це є, він не блукає
    struct Hunting {
        entt::entity target;
        int unseen = 0;                    // скільки тіків не бачив цілі
        int cooldown = 0;                  // тіків до наступного удару
        std::vector<core::BlockPos> path;  // куди ступати, крок за кроком
        std::size_t next = 0;              // який крок зараз
        bool searched = false;             // чи шукали шлях бодай раз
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
