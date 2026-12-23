//
// Created by ImMurMurCat on 23.12.2026.
//

#include "Movement.hpp"

#include <tracy/Tracy.hpp>

#include "Components.hpp"


namespace gc::entity {
    void move(entt::registry &registry, float dt) {
        ZoneScoped;
        auto view = registry.view<Position, const Velocity>();
        for (auto [entity, position, velocity] : view.each()) {
            position.x += velocity.x * dt;
            position.y += velocity.y * dt;
            position.z += velocity.z * dt;
        }
    }
}
