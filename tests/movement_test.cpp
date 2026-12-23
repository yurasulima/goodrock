#include <catch2/catch_test_macros.hpp>

#include "entity/Components.hpp"
#include "entity/Movement.hpp"

using namespace gc::entity;

TEST_CASE("move зсуває лише сутності зі швидкістю") {
    entt::registry registry;

    const auto moving = registry.create();
    registry.emplace<Position>(moving, 0.f, 0.f, 0.f);
    registry.emplace<Velocity>(moving, 2.f, 0.f, -4.f);

    const auto still = registry.create();
    registry.emplace<Position>(still, 5.f, 16.f, 5.f);

    move(registry, 0.5f);

    CHECK(registry.get<Position>(moving).x == 1.f);
    CHECK(registry.get<Position>(moving).z == -2.f);
    CHECK(registry.get<Position>(still).x == 5.f);
}