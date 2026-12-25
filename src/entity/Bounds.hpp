#pragma once

#include <algorithm>
#include <entt/entity/registry.hpp>

#include "Components.hpp"

namespace gc::entity {
    // тіло гравця або зомбі, трохи менше за справжнє (0.6 на 1.8)
    inline constexpr float HALF_WIDTH = 0.25f;
    inline constexpr float HEIGHT = 1.8f;
    inline constexpr float FEET_GAP = 0.3f;  // позиція від клієнта трохи запізнюється

    inline bool touchesBlock(const Position& feet, int x, int y, int z) {
        const auto bx = static_cast<float>(x);
        const auto by = static_cast<float>(y);
        const auto bz = static_cast<float>(z);
        return feet.x + HALF_WIDTH > bx && feet.x - HALF_WIDTH < bx + 1.f && feet.y + HEIGHT > by &&
               feet.y + FEET_GAP < by + 1.f && feet.z + HALF_WIDTH > bz && feet.z - HALF_WIDTH < bz + 1.f;
    }

    inline bool isOccupied(const entt::registry& registry, int x, int y, int z) {
        const auto view = registry.view<const Position>(entt::exclude<DroppedItem>);
        return std::ranges::any_of(view,
                                   [&](entt::entity e) { return touchesBlock(view.get<const Position>(e), x, y, z); });
    }

}  // namespace gc::entity
