#pragma once

#include <algorithm>
#include <entt/entity/registry.hpp>

#include "Components.hpp"

namespace gc::entity {
    // тіло гравця або зомбі, трохи менше за справжнє (0.6 на 1.8)
    inline constexpr float HALF_WIDTH = 0.25f;
    inline constexpr float HEIGHT = 1.8f;
    inline constexpr float FEET_GAP = 0.3f;  // позиція від клієнта трохи запізнюється

    // Яку частину клітинки займає блок, від 0 до 1 по кожній осі; без уточнень усю
    struct Box {
        float minX = 0.f, minY = 0.f, minZ = 0.f;
        float maxX = 1.f, maxY = 1.f, maxZ = 1.f;
    };

    inline bool touchesBlock(const Position& feet, int x, int y, int z, const Box& box = {}) {
        const auto bx = static_cast<float>(x);
        const auto by = static_cast<float>(y);
        const auto bz = static_cast<float>(z);
        return feet.x + HALF_WIDTH > bx + box.minX && feet.x - HALF_WIDTH < bx + box.maxX &&
               feet.y + HEIGHT > by + box.minY && feet.y + FEET_GAP < by + box.maxY &&
               feet.z + HALF_WIDTH > bz + box.minZ && feet.z - HALF_WIDTH < bz + box.maxZ;
    }

    inline bool isOccupied(const entt::registry& registry, int x, int y, int z, const Box& box = {}) {
        const auto view = registry.view<const Position>(entt::exclude<DroppedItem>);
        return std::ranges::any_of(view, [&](entt::entity e) {
            return touchesBlock(view.get<const Position>(e), x, y, z, box);
        });
    }





}  // namespace gc::entity
