#include <catch2/catch_test_macros.hpp>

#include "entity/Components.hpp"
#include "entity/Movement.hpp"

using namespace gc;

TEST_CASE("моб падає і стає на землю") {
    const world::BlockStorage blocks{1};
    entt::registry registry;
    const auto e = registry.create();
    registry.emplace<entity::Position>(e, 0.5f, 20.f, 0.5f);
    registry.emplace<entity::Velocity>(e, 0.f, 0.f, 0.f);

    for (int i = 0; i < 40; ++i) {
        entity::move(registry, blocks, 0.05f);
    }
    CHECK(registry.get<entity::Position>(e).y == 16.f);
}

TEST_CASE("моб не виходить за край завантаженого світу") {
    const world::BlockStorage blocks{0};  // один чанк: x і z від 0 до 15
    entt::registry registry;
    const auto e = registry.create();
    registry.emplace<entity::Position>(e, 15.5f, 16.f, 8.f);
    registry.emplace<entity::Velocity>(e, 2.f, 0.f, 0.f);  // іде просто до краю

    for (int i = 0; i < 100; ++i) {
        entity::move(registry, blocks, 0.05f);
    }
    const auto& p = registry.get<entity::Position>(e);
    CHECK(p.x < 16.f);
    CHECK(p.y == 16.f);
}