#include "Combat.hpp"

#include <array>
#include <cmath>
#include <string_view>

#include "Hunting.hpp"
#include "World.hpp"
#include "entity/Wander.hpp"
#include "world/item/Items.hpp"

namespace gc::game {
    namespace {
        constexpr int IMMUNE_TICKS = 10;       // пів секунди, як у ванілі
        constexpr int DEATH_TICKS = 20;        // стільки клієнт показує падіння
        constexpr float KNOCK_SPEED = 5.f;     // блоків за секунду
        constexpr float KNOCK_UP = 8.f;        // підлітає десь на блок
        constexpr float KNOCK_TIME = 0.5f;     // секунд, рівно стільки триває політ

        void dropItem(World& world, const entity::Position& feet, std::string_view name, int count) {
            auto& random = world.random();
            const float angle = static_cast<float>(random() % 628) / 100.f;  // радіани
            world.commands().push(SpawnItem{
                    .position = {.x = feet.x, .y = feet.y + 0.5f, .z = feet.z},
                    .velocity = {.x = std::cos(angle), .y = 4.f, .z = std::sin(angle)},
                    .item = {.id = world::itemId(name), .count = static_cast<std::uint8_t>(count)}});
        }

        // числа з ванільної таблиці loot_tables/entities/zombie.json
        void dropZombieLoot(World& world, const entity::Position& feet, bool byPlayer) {
            auto& random = world.random();
            if (const int flesh = static_cast<int>(random() % 3); flesh > 0) {
                dropItem(world, feet, "minecraft:rotten_flesh", flesh);
            }
            if (byPlayer && random() % 40 == 0) {  // 2.5%
                constexpr std::array<std::string_view, 3> RARE{"minecraft:iron_ingot", "minecraft:carrot",
                                                               "minecraft:potato"};
                dropItem(world, feet, RARE.at(random() % RARE.size()), 1);
            }
        }
    }  // namespace

    void hurtMob(World& world, entt::registry& registry, const HurtMob& hit) {
        // поки команда чекала, моб міг зникнути, загинути або отримати інший удар
        if (!registry.valid(hit.target)) {
            return;
        }
        auto* health = registry.try_get<entity::Health>(hit.target);
        if (!health || health->points <= 0 || health->immune > 0) {
            return;
        }
        health->points -= hit.damage;
        health->immune = IMMUNE_TICKS;

        const auto feet = registry.get<entity::Position>(hit.target);
        if (hit.from) {
            const float dx = feet.x - hit.from->x;
            const float dz = feet.z - hit.from->z;
            if (const float distance = std::hypot(dx, dz); distance > 0.01f) {
                registry.replace<entity::Velocity>(hit.target, dx / distance * KNOCK_SPEED, KNOCK_UP,
                                                   dz / distance * KNOCK_SPEED);
                registry.emplace_or_replace<entity::Knocked>(hit.target, KNOCK_TIME);
                registry.get<entity::Mob>(hit.target).yaw = entity::yawTowards(-dx, -dz);  // обличчям до кривдника
            }
        }

        const auto id = registry.get<entity::NetworkActor>(hit.target).runtimeId;
        if (health->points > 0) {
            world.mobEvents().push_back({.id = id, .kind = MobEvent::Kind::HURT});
            hunt(registry, hit.target, hit.attacker);
            return;
        }
        world.mobEvents().push_back({.id = id, .kind = MobEvent::Kind::DIED});
        registry.remove<entity::Wander, entity::Hunting>(hit.target);
        if (!hit.from) {
            registry.replace<entity::Velocity>(hit.target, 0.f, 0.f, 0.f);  // згорів на ходу: далі не йде
        }
        registry.emplace<entity::Dying>(hit.target, DEATH_TICKS);
        dropZombieLoot(world, feet, hit.attacker != entt::null);
    }

    void tickCombat(World& world, entt::registry& registry, float dt) {
        for (auto [e, health] : registry.view<entity::Health>().each()) {
            if (health.immune > 0) {
                --health.immune;
            }
        }
        for (auto [e, knocked, velocity] : registry.view<entity::Knocked, entity::Velocity>().each()) {
            knocked.timeLeft -= dt;
            if (knocked.timeLeft <= 0.f) {
                velocity.x = 0.f;
                velocity.z = 0.f;
                registry.remove<entity::Knocked>(e);
            }
        }
        for (auto [e, dying] : registry.view<entity::Dying>().each()) {
            if (--dying.ticksLeft == 0) {
                world.commands().push(Despawn{e});
            }
        }
    }
}  // namespace gc::game
