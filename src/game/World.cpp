#include "World.hpp"

 
#include "entity/Movement.hpp"
#include "entity/Wander.hpp"
#include <cmath>

#include "world/TerrainGenerator.hpp"
#include "world/block/Blocks.hpp"

namespace gc::game {

    namespace {
        constexpr float ITEM_LIFETIME = 300.f;  // 5 хвилин
    }

    World::World(int radius, const world::ChunkSource& source) : blocks_{radius, source} {}

    entt::entity World::addPlayer(entity::Position position) {
        const auto e = registry_.create();
        registry_.emplace<entity::Position>(e, position);
        registry_.emplace<entity::NetworkActor>(e, nextId_++);
        registry_.emplace<entity::Player>(e);
        return e;
    }
    void World::spawnMobs(int count) {
        const int side = static_cast<int>(std::ceil(std::sqrt(static_cast<float>(count))));
        const float step = 136.f / static_cast<float>(side);  // від -60 до 76
        for (int i = 0; i < count; ++i) {
            const float x = -60.f + (i % side) * step;
            const float z = -60.f + (i / side) * step;
            const int ground = world::surfaceHeight(static_cast<int>(std::floor(x)), static_cast<int>(std::floor(z)));
            commands_.push(SpawnMob{{.x = x, .y = static_cast<float>(ground + 1), .z = z}});
        }
    }

    void World::applyCommands() {
        for (const auto& command : commands_.take()) {
            if (const auto* spawn = std::get_if<SpawnMob>(&command)) {
                const auto e = registry_.create();
                const auto id = nextId_++;
                registry_.emplace<entity::Position>(e, spawn->position);
                registry_.emplace<entity::Velocity>(e, 0.f, 0.f, 0.f);
                registry_.emplace<entity::Wander>(e, 0.f, static_cast<std::uint32_t>(id) * 2654435761u);
                registry_.emplace<entity::NetworkActor>(e, id);
            } else if (const auto* drop = std::get_if<SpawnItem>(&command)) {
                const auto e = registry_.create();
                registry_.emplace<entity::Position>(e, drop->position);
                registry_.emplace<entity::Velocity>(e, drop->velocity);
                registry_.emplace<entity::DroppedItem>(e, drop->item);
                registry_.emplace<entity::NetworkActor>(e, nextId_++);
            } else if (const auto* despawn = std::get_if<Despawn>(&command)) {
                // двічі видалити ту саму сутність не можна
                if (registry_.valid(despawn->target)) {
                    registry_.destroy(despawn->target);
                }
            }
        }
    }

    void World::tick(float dt) {

        applyCommands();
        entity::wander(registry_, dt);
        entity::move(registry_, blocks_, dt);
        entity::moveItems(registry_, blocks_, dt);
        for (auto [e, item] : registry_.view<entity::DroppedItem>().each()) {
            item.age += dt;
            if (item.age > ITEM_LIFETIME) {
                commands_.push(Despawn{e});  // зникне на початку наступного тіка
            }
        }
        grid_.rebuild(registry_);
    }
}
