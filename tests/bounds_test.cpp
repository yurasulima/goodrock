#include "entity/Bounds.hpp"

#include <catch2/catch_test_macros.hpp>

using namespace gc::entity;

TEST_CASE("блок не можна поставити в ноги чи голову") {
    entt::registry registry;
    registry.emplace<Position>(registry.create(), 0.5f, 16.f, 0.5f);

    CHECK(isOccupied(registry, 0, 16, 0));        // ноги
    CHECK(isOccupied(registry, 0, 17, 0));        // голова
    CHECK_FALSE(isOccupied(registry, 0, 15, 0));  // під ногами
    CHECK_FALSE(isOccupied(registry, 0, 18, 0));  // над головою
    CHECK_FALSE(isOccupied(registry, 1, 16, 0));  // поруч
}

TEST_CASE("гравець на межі займає обидва блоки") {
    CHECK(touchesBlock({1.f, 16.f, 0.5f}, 0, 16, 0));
    CHECK(touchesBlock({1.f, 16.f, 0.5f}, 1, 16, 0));
}

TEST_CASE("впритул до стіни та в стрибку блок ставиться") {
    CHECK_FALSE(touchesBlock({0.7f, 16.f, 0.5f}, 1, 16, 0));
    CHECK_FALSE(touchesBlock({0.5f, 16.75f, 0.5f}, 0, 16, 0));
}
