// src/game/World.hpp
#pragma once
#include <cstdint>
#include <entt/entity/registry.hpp>
#include "CommandBuffer.hpp"
#include "entity/SpatialGrid.hpp"
#include "world/BlockStorage.hpp"
#include "protocol/Constants.hpp"

namespace gc::world {
    class World {
    public:
        World();

        world::BlockStorage& blocks() { return blocks_; }
        const world::BlockStorage& blocks() const { return blocks_; }
        entt::entity addPlayer();
        void spawnMobs(int count);
        void tick(float dt);  // wander, потім move
        const entt::registry& registry() const { return registry_; }
        CommandBuffer& commands() { return commands_; }
        void setPosition(entt::entity e, entity::Position position) {
            registry_.replace<entity::Position>(e, position);
        }
        const entity::SpatialGrid& grid() const { return grid_; }
    private:
        world::BlockStorage blocks_{protocol::CHUNK_RADIUS};
        void applyCommands();
        CommandBuffer commands_;
        std::uint64_t nextId_ = 2;  // 1 це гравець
        entt::registry registry_;
        entity::SpatialGrid grid_;
    };
}
