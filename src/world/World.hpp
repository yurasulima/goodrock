// src/game/World.hpp
#pragma once
#include <cstdint>
#include <entt/entity/registry.hpp>
#include "CommandBuffer.hpp"


namespace gc::world {
    class World {
    public:
        entt::entity addPlayer();
        void spawnMobs(int count);
        void tick(float dt);  // wander, потім move
        const entt::registry& registry() const { return registry_; }
        CommandBuffer& commands() { return commands_; }
        void setPosition(entt::entity e, entity::Position position) {
            registry_.replace<entity::Position>(e, position);
        }
    private:
        void applyCommands();
        CommandBuffer commands_;
        std::uint64_t nextId_ = 2;  // 1 це гравець
        entt::registry registry_;
    };
}