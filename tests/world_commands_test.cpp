#include <catch2/catch_test_macros.hpp>

#include "world/World.hpp"

using namespace gc;

TEST_CASE("команди виконуються на наступному тіку") {
    world::World world;
    world.spawnMobs(3);
    const auto view = [&] { return world.registry().view<const entity::NetworkActor>(); };
    CHECK(view().size() == 0);

    world.tick(0.05f);
    REQUIRE(view().size() == 3);

    const auto victim = view().front();
    world.commands().push(world::Despawn{victim});
    world.commands().push(world::Despawn{victim});  // повторно не має падати
    world.tick(0.05f);
    CHECK(view().size() == 2);
}