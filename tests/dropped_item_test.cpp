#include <catch2/catch_test_macros.hpp>

#include "entity/Bounds.hpp"
#include "game/Inventory.hpp"
#include "game/World.hpp"

using namespace gc;

TEST_CASE("викинуте зі слота чекає на сервер") {
    game::Inventory inventory;
    inventory.put(0, 1, 10);
    REQUIRE(inventory.drop(0, 3));
    CHECK_FALSE(inventory.drop(0, 8));  // лишилося тільки 7
    CHECK(inventory.at(0).count == 7);

    const auto dropped = inventory.takeDropped();
    REQUIRE(dropped.size() == 1);
    CHECK(dropped[0].id == 1);
    CHECK(dropped[0].count == 3);
    CHECK(inventory.takeDropped().empty());
}

TEST_CASE("предмет летить, падає, лежить і зникає") {
    game::World world{1};
    world.commands().push(game::SpawnItem{.position = {.x = 2.5f, .y = 18.f, .z = 2.5f},
                                          .velocity = {.x = 8.f, .y = 0.f, .z = 0.f},
                                          .item = {.id = 1, .count = 3}});
    for (int i = 0; i < 60; ++i) {
        world.tick(0.05f);
    }
    const auto items = world.registry().view<const entity::DroppedItem>();
    REQUIRE(items.size() == 1);
    const auto e = items.front();
    const auto p = world.registry().get<entity::Position>(e);
    CHECK(p.x > 4.f);
    CHECK(p.y == 16.f);
    CHECK_FALSE(world.registry().get<entity::DroppedItem>(e).moved);
    CHECK_FALSE(entity::isOccupied(world.registry(), static_cast<int>(p.x), 16, 2));  // блок ставити не заважає

    for (int i = 0; i < 6000; ++i) {
        world.tick(0.05f);
    }
    CHECK(world.registry().view<const entity::DroppedItem>().size() == 0);
}
