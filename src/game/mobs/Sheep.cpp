#include "MobRegistry.hpp"

namespace gc::game {
    void addSheep(MobRegistry& mobs) {
        using namespace entity;
        mobs.add("minecraft:sheep",
                 Body{.width = 0.9f, .height = 1.3f},
                 Health{.points = 8},
                 Walks{.speed = 1.5f},
                 Spawns{.place = Spawns::Place::GRASS, .weight = 12, .packMin = 2, .packMax = 3},
                 Drops{{
                     {.items = {"minecraft:white_wool"}},
                     {.items = {"minecraft:mutton"}, .min = 1, .max = 2},
                 }});
    }
}