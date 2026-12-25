#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <vector>

#include "game/Inventory.hpp"
#include "game/World.hpp"

using namespace gc;

namespace {
    game::SpawnItem at(float x, std::int16_t id, std::uint8_t count) {
        return {.position = {.x = x, .y = 16.f, .z = 2.5f}, .velocity = {}, .item = {.id = id, .count = count}};
    }

    std::vector<int> counts(const game::World& world) {
        std::vector<int> result;
        for (auto [e, item] : world.registry().view<const entity::DroppedItem>().each()) {
            if (item.count > 0) {
                result.push_back(item.count);
            }
        }
        std::ranges::sort(result);
        return result;
    }
}  // namespace

TEST_CASE("підібране спершу доповнює початі стаки") {
    game::Inventory inventory;
    inventory.put(3, 1, 60);
    CHECK(inventory.add(1, 10) == 0);
    CHECK(inventory.at(3).count == 64);
    CHECK(inventory.at(0).id == 1);
    CHECK(inventory.at(0).count == 6);
}

TEST_CASE("у повний інвентар влазить лише частина") {
    game::Inventory inventory;
    for (int slot = 0; slot < game::Inventory::SLOTS; ++slot) {
        inventory.put(slot, 2, 64);
    }
    CHECK(inventory.add(1, 5) == 5);
    inventory.put(7, 1, 62);
    CHECK(inventory.add(1, 5) == 3);
    CHECK(inventory.at(7).count == 64);
}

TEST_CASE("однакові предмети в одному блоці злипаються") {
    game::World world{1};
    for (int i = 0; i < 5; ++i) {
        world.commands().push(at(2.1f + 0.15f * static_cast<float>(i), 1, 1));
    }
    world.commands().push(at(2.5f, 2, 1));  // інший предмет
    world.commands().push(at(5.5f, 1, 1));  // далеко
    for (int i = 0; i < 12; ++i) {
        world.tick(0.05f);
    }
    CHECK(counts(world) == std::vector{1, 1, 5});
    CHECK(world.registry().view<const entity::DroppedItem>().size() == 3);
}

TEST_CASE("під час злиття нічого не губиться і стак не більший за 64") {
    game::World world{1};
    for (int i = 0; i < 100; ++i) {
        world.commands().push(at(2.5f, 1, 3));
    }
    for (int i = 0; i < 12; ++i) {
        world.tick(0.05f);
    }
    int total = 0;
    for (const int count : counts(world)) {
        CHECK(count <= 64);
        total += count;
    }
    CHECK(total == 300);
    CHECK(counts(world).size() == 5);
}

TEST_CASE("забраний предмет зникає") {
    game::World world{1};
    world.commands().push(at(2.5f, 1, 3));
    world.tick(0.05f);
    const auto view = world.registry().view<const entity::DroppedItem>();
    REQUIRE(view.size() == 1);
    world.removeItem(view.front());
    CHECK(counts(world).empty());
    world.tick(0.05f);
    CHECK(world.registry().view<const entity::DroppedItem>().size() == 0);
}
