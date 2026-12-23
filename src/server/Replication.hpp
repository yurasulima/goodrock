#pragma once

#include <entt/entity/registry.hpp>
#include "entity/SpatialGrid.hpp"
#include <cstdint>
#include <unordered_set>
#include "Session.hpp"

namespace gc::server {
    // known: id мобів, яких цей гравець уже бачить
    void replicate(const entt::registry& registry, const entity::SpatialGrid& grid, entity::Position center,
                   Session& session, std::unordered_set<std::uint64_t>& known);
}