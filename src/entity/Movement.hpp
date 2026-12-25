#pragma once

#include <entt/entity/registry.hpp>

#include "world/BlockStorage.hpp"

namespace gc::entity {
    void move(entt::registry& registry, const world::BlockStorage& blocks, float dt);
    void moveItems(entt::registry& registry, const world::BlockStorage& blocks, float dt);
}  // namespace gc::entity
