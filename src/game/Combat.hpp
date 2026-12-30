#pragma once

#include <cstdint>
#include <entt/entity/registry.hpp>

#include "CommandBuffer.hpp"

namespace gc::game {
    class World;

    // Що сталося з мобом. Як і події блоків, World лише записує, а Server показує гравцям
    struct MobEvent {
        enum class Kind { HURT, DIED };

        std::uint64_t id;  // NetworkActor::runtimeId
        Kind kind;
    };

    inline constexpr int MOB_HEALTH = 20;  // у зомбі; коли з'являться інші види, стане таблицею

    // registry належить world: ззовні світ віддає його лише для читання
    void hurtMob(World& world, entt::registry& registry, const HurtMob& hit);
    // щотіка: минає захист після удару, закінчується політ, зникають загиблі
    void tickCombat(World& world, entt::registry& registry, float dt);
}  // namespace gc::game
