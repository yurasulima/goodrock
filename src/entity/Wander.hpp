#pragma once

#include <entt/entity/registry.hpp>

namespace gc::entity {
    // кут у градусах, під яким треба дивитися, щоб бачити точку, зсунуту на dx, dz
    float yawTowards(float dx, float dz);
    void wander(entt::registry& registry, float dt);
    void spawnMobs(entt::registry& registry, int count);
}  // namespace gc::entity
