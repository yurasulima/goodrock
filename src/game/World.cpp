#include "World.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>
#include "Farming.hpp"
#include "entity/Movement.hpp"
#include "entity/Wander.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"
#include "Burning.hpp"
#include "Hunting.hpp"
namespace gc::game {
    namespace {
        constexpr float ITEM_LIFETIME = 300.f; // 5 хвилин
    }

    World::World(int radius, const world::ChunkSource &source, std::uint32_t randomSeed)
        : source_{source}, blocks_{radius, source}, random_{randomSeed} {
    }

    entt::entity World::addPlayer(entity::Position position) {
        const auto e = registry_.create();
        registry_.emplace<entity::Position>(e, position);
        registry_.emplace<entity::NetworkActor>(e, nextId_++);
        registry_.emplace<entity::Player>(e);
        return e;
    }

    void World::spawnMobs(int count) {
        const int side = static_cast<int>(std::ceil(std::sqrt(static_cast<float>(count))));
        const float step = 136.f / static_cast<float>(side);
        const auto &generator = source_.generator();
        const auto center = generator.spawn(); // по 68 блоків у кожен бік від нього
        for (int i = 0; i < count; ++i) {
            const float x = static_cast<float>(center.x - 68) + static_cast<float>(i % side) * step;
            const float z = static_cast<float>(center.z - 68) + static_cast<float>(i / side) * step;
            const int ground = generator.
                    surfaceHeight(static_cast<int>(std::floor(x)), static_cast<int>(std::floor(z)));
            commands_.push(SpawnMob{.position = {.x = x, .y = static_cast<float>(ground + 1), .z = z}});
        }
    }
    void World::setPrey(entt::entity e, bool prey) {
        if (prey) {
            registry_.emplace_or_replace<entity::Prey>(e);
        } else {
            registry_.remove<entity::Prey>(e);
        }
    }
    void World::removeItem(entt::entity e) {
        registry_.get<entity::DroppedItem>(e).count = 0; // цього ж тіка його вже ніхто не візьме
        commands_.push(Despawn{e});
    }

    void World::tick(float dt) {
        applyCommands();
        setTime(time_ + 1);

        furnaces_.tick(blocks_);
        water_.tick(*this);
        for (const auto at: blocks_.pickRandomTicks(random_)) {
            tickFarmland(blocks_, at);
            tickCrop(blocks_, at, random_);
        }
        spawner_.tick(*this);
        tickCombat(*this, registry_, dt);
        tickBurning(*this, registry_);
        tickHunting(*this, registry_);
        entity::wander(registry_, dt);
        entity::move(registry_, blocks_, dt);
        entity::moveItems(registry_, blocks_, dt);
        for (auto [e, item]: registry_.view<entity::DroppedItem>().each()) {
            item.age += dt;
            if (item.age > ITEM_LIFETIME) {
                commands_.push(Despawn{e}); // зникне на початку наступного тіка
            }
        }
        if (++ticks_ % 10 == 0) {
            mergeItems();
        }
        grid_.rebuild(registry_);
    }

    void World::applyCommands() {
        for (const auto &command: commands_.take()) {
            if (const auto *spawn = std::get_if<SpawnMob>(&command)) {
                const auto e = registry_.create();
                const auto id = nextId_++;
                registry_.emplace<entity::Position>(e, spawn->position);
                registry_.emplace<entity::Velocity>(e, 0.f, 0.f, 0.f);
                registry_.emplace<entity::Mob>(e, spawn->type);
                registry_.emplace<entity::Health>(e, MOB_HEALTH);
                if (spawn->walks) {
                    registry_.emplace<entity::Wander>(e, 0.f, static_cast<std::uint32_t>(id) * 2654435761u);
                }
                if (spawn->natural) {
                    registry_.emplace<entity::Natural>(e, *spawn->natural);
                }
                registry_.emplace<entity::NetworkActor>(e, id);
            } else if (const auto *drop = std::get_if<SpawnItem>(&command)) {
                const auto e = registry_.create();
                registry_.emplace<entity::Position>(e, drop->position);
                registry_.emplace<entity::Velocity>(e, drop->velocity);
                registry_.emplace<entity::DroppedItem>(e, drop->item);
                registry_.emplace<entity::NetworkActor>(e, nextId_++);
            } else if (const auto *hit = std::get_if<HurtMob>(&command)) {
                hurtMob(*this, registry_, *hit);
            } else if (const auto *despawn = std::get_if<Despawn>(&command)) {
                // двічі видалити ту саму сутність не можна
                if (registry_.valid(despawn->target)) {
                    registry_.destroy(despawn->target);
                }
            }
        }
    }

    // однакові предмети в межах одного блока стають одним стаком
    void World::mergeItems() {
        using Key = std::tuple<int, int, int, std::int16_t>;
        std::map<Key, entt::entity> first;
        for (auto [e, p, item]: registry_.view<const entity::Position, entity::DroppedItem>().each()) {
            const int max = world::items().maxStack(item.id);
            if (item.count == 0 || item.count >= max) {
                continue;
            }
            const Key key{
                static_cast<int>(std::floor(p.x)), static_cast<int>(std::floor(p.y)),
                static_cast<int>(std::floor(p.z)), item.id
            };
            const auto [it, isFirst] = first.try_emplace(key, e);
            if (isFirst) {
                continue;
            }
            auto &target = registry_.get<entity::DroppedItem>(it->second);
            if (target.count + item.count > max) {
                it->second = e; // той уже майже повний, далі збираємо в цей
                continue;
            }
            target.count = static_cast<std::uint8_t>(target.count + item.count);
            target.age = std::min(target.age, item.age);
            target.pickupAfter = std::max(target.pickupAfter, item.pickupAfter);
            target.grown = true;
            removeItem(e);
        }
    }
} // namespace gc::game
