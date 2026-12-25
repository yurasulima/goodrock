#pragma once

#include <entt/entity/registry.hpp>

namespace gc::entity {
    void wander(entt::registry& registry, float dt);
    void spawnMobs(entt::registry& registry, int count);
}  // namespace gc::entity
