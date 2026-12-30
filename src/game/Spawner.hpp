#pragma once

#include <vector>

#include "core/Types.hpp"
#include "entity/Components.hpp"

namespace gc::game {
    class World;

    // Поява й зникнення монстрів, числа як у Bedrock. Поки знає лише зомбі
    class Spawner {
    public:
        void tick(World& world);

    private:
        void despawn(World& world);
        void trySpawn(World& world, int cx, int cz);
        void spawnPack(World& world, core::BlockPos first, bool surface);
        bool canAppear(const World& world, core::BlockPos at) const;
        float nearestPlayer(entity::Position to) const;  // квадрат відстані

        std::vector<entity::Position> players_;  // де вони цього тіка
    };
}  // namespace gc::game
