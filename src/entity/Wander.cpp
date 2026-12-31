#include "Wander.hpp"

#include <cmath>
#include <numbers>

#include "Components.hpp"

namespace gc::entity {
    namespace {
        // xorshift: повертає число від 0 до 1
        float random(std::uint32_t& seed) {
            seed ^= seed << 13;
            seed ^= seed >> 17;
            seed ^= seed << 5;
            return static_cast<float>(seed >> 8) / 16777216.f;
        }
    }  // namespace

    float yawTowards(float dx, float dz) {
        const float degrees = std::atan2(-dx, dz) * 180.f / std::numbers::pi_v<float>;
        return degrees < 0.f ? degrees + 360.f : degrees;
    }

    void wander(entt::registry& registry, float dt) {
        for (auto [entity, velocity, state, walks] :
       registry.view<Velocity, Wander, const Walks>(entt::exclude<Knocked, Hunting>).each()) {
            state.timeLeft -= dt;
            if (state.timeLeft <= 0.f) {
                const float angle = random(state.seed) * 2.f * std::numbers::pi_v<float>;
                velocity.x = std::cos(angle) * walks.speed;
                velocity.z = std::sin(angle) * walks.speed;
                state.timeLeft = 1.f + random(state.seed) * 3.f;
            }
            if (auto* mob = registry.try_get<Mob>(entity)) {
                mob->yaw = yawTowards(velocity.x, velocity.z);  // дивиться туди, куди йде
            }
        }
    }



    void spawnMobs(entt::registry& registry, int count) {
        for (int i = 0; i < count; ++i) {
            const auto e = registry.create();
            registry.emplace<Walks>(e, 2.f);
            registry.emplace<Position>(e, 0.f, 16.f, 0.f);
            registry.emplace<Velocity>(e, 0.f, 0.f, 0.f);
            registry.emplace<Wander>(e, 0.f, static_cast<std::uint32_t>(i + 1) * 2654435761u);
        }
    }
}  // namespace gc::entity
