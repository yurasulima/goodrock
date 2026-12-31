#include <catch2/catch_test_macros.hpp>
#include <stdexcept>
#include <string>

#include "game/mobs/Mobs.hpp"

using namespace gc;

TEST_CASE("моб отримує рівно ті компоненти, що в його файлі") {
    game::MobRegistry mobs;
    mobs.add("minecraft:cow", entity::Health{.points = 10}, entity::Walks{.speed = 1.5f});
    entt::registry registry;
    const auto first = registry.create();
    const auto second = registry.create();
    mobs.build("minecraft:cow", registry, first);
    mobs.build("minecraft:cow", registry, second);

    registry.get<entity::Health>(first).points = 1;
    CHECK(registry.get<entity::Health>(second).points == 10);  // у кожного своє здоров'я
    CHECK(registry.get<entity::Mob>(first).type == "minecraft:cow");
    CHECK_FALSE(registry.any_of<entity::Hunts, entity::BurnsInSun, entity::Drops>(first));
}

TEST_CASE("назва моба з реєстру живе довше за рядок, яким питали") {
    std::string_view found;
    {
        const std::string asked = "minecraft:zombie";
        found = game::mobs().find(asked);
    }
    CHECK(found == "minecraft:zombie");
    CHECK(game::mobs().find("minecraft:nobody").empty());
}

TEST_CASE("двох мобів з однією назвою додати не можна") {
    game::MobRegistry mobs;
    mobs.add("minecraft:cow", entity::Health{.points = 10});
    CHECK_THROWS_AS(mobs.add("minecraft:cow", entity::Health{.points = 5}), std::logic_error);
}
