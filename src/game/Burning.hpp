#pragma once

#include <entt/entity/registry.hpp>

namespace gc::game {
    class World;

    // Щотіка: удень зомбі під відкритим небом займаються, вогонь забирає здоров'я, вода гасить
    void tickBurning(World& world, entt::registry& registry);
}  // namespace gc::game
