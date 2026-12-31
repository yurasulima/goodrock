#pragma once

#include <vector>

#include "core/Types.hpp"
#include "entity/Components.hpp"

namespace gc::game {
    class World;

    // Поява й зникнення мобів, числа як у Bedrock. Хто де з'являється, каже entity::Spawns у файлі моба
    class Spawner {
    public:
        void tick(World& world);

    private:
        void despawn(World& world);
        void trySpawn(World& world, int cx, int cz);
        void spawnPack(World& world, core::BlockPos first, entity::Spawns::Place place, bool surface);
        bool canAppear(const World& world, core::BlockPos at, entity::Spawns::Place place) const;
        float nearestPlayer(entity::Position to) const;  // квадрат відстані

        std::vector<entity::Position> players_;  // де вони цього тіка
    };
}  // namespace gc::game
