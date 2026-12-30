#pragma once

#include <entt/entity/registry.hpp>

namespace gc::game {
    class World;

    // Щотіка: зомбі помічають гравців, ідуть до них і б'ють. registry належить world
    void tickHunting(World& world, entt::registry& registry);
    // починає гнатися, навіть якщо не бачить: так зомбі відповідає на удар
    void hunt(entt::registry& registry, entt::entity mob, entt::entity target);
}  // namespace gc::game
