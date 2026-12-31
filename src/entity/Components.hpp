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
    // Уміння: їх перелічено у файлі моба (game/mobs), під час гри вони не змінюються

    // блукає, коли немає справ
    struct Walks {
        float speed;  // блоків за секунду
    };
    // женеться за гравцями й б'є
    struct Hunts {
        float notice;  // звідки помічає, у блоках
        float lose;    // далі забуває
        int damage;    // 1 це пів серця
        float speed;   // блоків за секунду, коли женеться
    };
    // удень під відкритим небом займається
    struct BurnsInSun {};
    // один рядок таблиці дропу
    struct Drop {
        std::vector<std::string_view> items;  // випаде щось одне з них
        int min = 1;
        int max = 1;
        float chance = 1.f;         // від 0 до 1
        bool byPlayerOnly = false;  // лише коли вбив гравець
    };
    // що лишає після смерті
    struct Drops {
        std::vector<Drop> list;
    };
    // розмір у блоках: за ним клієнт вирішує, чи влучив удар
    struct Body {
        float width;
        float height;
    };
    // з'являється сам; без цього лише від мода чи server.json
    struct Spawns {
        enum class Place { DARK, GRASS };  // у темряві чи на освітленій траві

        Place place;
        int weight;  // чим більше, тим частіше за інших у тому самому місці
        int packMin;
        int packMax;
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
