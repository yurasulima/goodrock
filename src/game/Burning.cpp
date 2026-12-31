#include "Burning.hpp"

#include <cmath>

#include "FallDamage.hpp"
#include "World.hpp"
#include "world/Light.hpp"

namespace gc::game {
    namespace {
        constexpr int BURN_TICKS = 8 * 20;  // стільки горить після того, як сховався від сонця
        constexpr int PERIOD = 20;          // раз на секунду забирає пів серця й перевіряє сонце

        bool isSunny(std::int64_t time) {
            const auto hour = time % DAY_LENGTH;
            return hour < 12'542 || hour >= 23'460;
        }

        bool isUnderSky(const world::BlockStorage& blocks, const entity::Position& p) {
            // повне світло неба буває лише там, де над головою нічого немає
            return world::skyLight(blocks, {.x = static_cast<int>(std::floor(p.x)),
                                            .y = static_cast<int>(std::floor(p.y)) + 1,
                                            .z = static_cast<int>(std::floor(p.z))}) == 15;
        }
    }  // namespace

    void tickBurning(World& world, entt::registry& registry) {
        const auto tell = [&](entt::entity e, MobEvent::Kind kind) {
            world.mobEvents().push_back({.id = registry.get<entity::NetworkActor>(e).runtimeId, .kind = kind});
        };
        if (isSunny(world.time())) {
            // лише ті, хто вміє ходити: нерухомі моби з модів стоять як статуї, їм сонце не шкодить
            for (auto [e, position, wander] :
        registry.view<const entity::Position, const entity::Wander, const entity::BurnsInSun>().each()) {
                const bool isTurn = (world.ticks() + static_cast<int>(entt::to_entity(e))) % PERIOD == 0;
                if (!isTurn || isInWater(world.blocks(), position) || !isUnderSky(world.blocks(), position)) {
                    continue;
                }
                if (auto* burning = registry.try_get<entity::Burning>(e)) {
                    burning->ticksLeft = BURN_TICKS;
                } else {
                    registry.emplace<entity::Burning>(e, BURN_TICKS);
                    tell(e, MobEvent::Kind::IGNITED);
                }
            }
        }
        for (auto [e, burning, position] : registry.view<entity::Burning, const entity::Position>().each()) {
            if (--burning.ticksLeft <= 0 || isInWater(world.blocks(), position)) {
                registry.remove<entity::Burning>(e);
                tell(e, MobEvent::Kind::EXTINGUISHED);
            } else if (burning.ticksLeft % PERIOD == 0) {
                world.commands().push(HurtMob{.target = e, .damage = 1});  // від вогню не відлітають
            }
        }
    }
}  // namespace gc::game
