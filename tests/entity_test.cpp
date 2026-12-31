#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <vector>

#include "entity/Components.hpp"
#include "entity/SpatialGrid.hpp"
#include "entity/Wander.hpp"

using namespace gc::entity;

TEST_CASE("сітка знаходить сусідів, зокрема за межею клітинки й нуля") {
    entt::registry registry;
    const auto spawn = [&](float x, float z) {
        const auto e = registry.create();
        registry.emplace<Position>(e, x, 16.f, z);
        registry.emplace<Velocity>(e, 0.f, 0.f, 0.f);
        return e;
    };
    const auto west = spawn(-1.f, -1.f);
    const auto here = spawn(1.f, 1.f);
    const auto distant = spawn(100.f, 0.f);
    const auto standing = registry.create();
    registry.emplace<Position>(standing, 0.f, 16.f, 0.f);  // без швидкості: гравець

    SpatialGrid grid;
    grid.rebuild(registry);
    const auto around = [&](float x, float z) {
        std::vector<entt::entity> found;
        grid.query(x, z, 5.f, [&](entt::entity e) { found.push_back(e); });
        return found;
    };
    const auto found = around(0.f, 0.f);
    CHECK(found.size() == 2);
    CHECK(std::ranges::contains(found, west));
    CHECK(std::ranges::contains(found, here));
    CHECK(around(100.f, 0.f) == std::vector{distant});

    registry.get<Position>(distant).x = 0.f;
    grid.rebuild(registry);
    CHECK(around(0.f, 0.f).size() == 3);
    CHECK(around(100.f, 0.f).empty());  // старе місце забуте
}

TEST_CASE("моб обирає напрямок, іде 2 блоки за секунду й потім змінює його") {
    entt::registry registry;
    const auto e = registry.create();
    registry.emplace<Velocity>(e, 0.f, -3.f, 0.f);
    registry.emplace<Walks>(e, 2.f);
    registry.emplace<Wander>(e, 0.f, 12345u);

    wander(registry, 0.05f);
    const auto first = registry.get<Velocity>(e);
    CHECK(std::abs(std::hypot(first.x, first.z) - 2.f) < 0.001f);
    CHECK(first.y == -3.f);  // падіння не чіпає

    wander(registry, 0.05f);
    CHECK(registry.get<Velocity>(e).x == first.x);  // ще йде туди ж
    for (int i = 0; i < 100; ++i) {
        wander(registry, 0.05f);  // не довше чотирьох секунд
    }
    CHECK(registry.get<Velocity>(e).x != first.x);
}
