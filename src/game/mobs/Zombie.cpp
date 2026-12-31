#include "MobRegistry.hpp"

namespace gc::game {
    void addZombie(MobRegistry& mobs) {
        using namespace entity;
        // числа з ванільних zombie.json: поведінка й loot_tables/entities
        mobs.add("minecraft:zombie",
        Body{.width = 0.6f, .height = 1.9f},
                 Health{.points = 20},
                 Walks{.speed = 2.f},
                 Hunts{.notice = 25.f, .lose = 35.f, .damage = 3, .speed = 2.3f},
                 BurnsInSun{},
                 Spawns{.place = Spawns::Place::DARK, .weight = 100, .packMin = 2, .packMax = 4},
                 Drops{{
                     {.items = {"minecraft:rotten_flesh"}, .min = 0, .max = 2},
                     {.items = {"minecraft:iron_ingot", "minecraft:carrot", "minecraft:potato"},
                      .chance = 0.025f,
                      .byPlayerOnly = true},
                 }});
    }
}  // namespace gc::game