#include <catch2/catch_test_macros.hpp>
#include <cstdint>

#include "game/CommandBuffer.hpp"
#include "game/GameMode.hpp"
#include "game/Inventory.hpp"
#include "game/World.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"

using namespace gc;
using game::Inventory;

TEST_CASE("режим гри читається з усіх варіантів назви") {
    for (const auto* text : {"survival", "s", "0"}) {
        CHECK(game::parseGameMode(text) == game::GameMode::SURVIVAL);
    }
    for (const auto* text : {"creative", "c", "1"}) {
        CHECK(game::parseGameMode(text) == game::GameMode::CREATIVE);
    }
    for (const auto* text : {"", "2", "Survival", "s "}) {
        CHECK_FALSE(game::parseGameMode(text));
    }
}

TEST_CASE("буфер команд віддає все один раз") {
    game::CommandBuffer buffer;
    buffer.push(game::SpawnMob{});
    buffer.push(game::Despawn{});
    CHECK(buffer.take().size() == 2);
    CHECK(buffer.take().empty());
}

TEST_CASE("слоти міняються місцями, крім того, куди падає взяте з меню") {
    Inventory inventory;
    inventory.put(0, 1, 5);
    inventory.put(1, 2, 7);
    REQUIRE(inventory.swap(0, 1));
    CHECK(inventory.at(0).id == 2);
    CHECK(inventory.at(1).count == 5);
    CHECK_FALSE(inventory.swap(0, Inventory::CREATED));
    CHECK_FALSE(inventory.move(0, Inventory::CREATED, 1));
    CHECK(inventory.at(0).count == 7);
}

TEST_CASE("забрати можна лише те, що є") {
    Inventory inventory;
    inventory.put(0, 1, 5);
    CHECK_FALSE(inventory.remove(0, 6));
    CHECK_FALSE(inventory.remove(0, 0));
    CHECK_FALSE(inventory.remove(0, -1));
    CHECK_FALSE(inventory.drop(0, -1));
    CHECK_FALSE(inventory.move(0, 0, 1));
    CHECK(inventory.at(0).count == 5);
    REQUIRE(inventory.remove(0, 5));
    CHECK(inventory.at(0).empty());
    CHECK(inventory.at(0).id == 0);  // порожній слот не пам'ятає, що в ньому було
    CHECK_FALSE(inventory.drop(0, 1));
    CHECK(inventory.takeDropped().empty());
}

TEST_CASE("предмет із курсора повертається у вільний слот") {
    Inventory inventory;
    CHECK_FALSE(inventory.returnItems());  // курсор порожній
    inventory.put(0, 1, 5);
    inventory.put(Inventory::CURSOR, 2, 3);
    REQUIRE(inventory.returnItems());
    CHECK(inventory.at(Inventory::CURSOR).empty());
    CHECK(inventory.at(1).id == 2);
    CHECK(inventory.at(1).count == 3);
}

TEST_CASE("предмет із курсора доповнює стак, а зайве падає на землю") {
    Inventory inventory;
    for (int slot = 0; slot < Inventory::SLOTS; ++slot) {
        inventory.put(slot, 1, 64);
    }
    inventory.put(4, 2, 60);
    inventory.put(Inventory::CURSOR, 2, 10);
    REQUIRE(inventory.returnItems());
    CHECK(inventory.at(Inventory::CURSOR).empty());
    CHECK(inventory.at(4).count == 64);
    const auto dropped = inventory.takeDropped();
    REQUIRE(dropped.size() == 1);
    CHECK(dropped[0].id == 2);
    CHECK(dropped[0].count == 6);
}

TEST_CASE("кожен новий стак має свій номер") {
    Inventory inventory;
    inventory.put(0, 1, 5);
    inventory.put(1, 1, 5);
    CHECK(inventory.at(0).stackId > 0);
    CHECK(inventory.at(0).stackId != inventory.at(1).stackId);
}

TEST_CASE("моби світу з'являються на поверхні й лишаються над землею") {
    game::World world{5};
    world.spawnMobs(20);
    world.tick(0.05f);
    const auto view = world.registry().view<const entity::Position, const entity::Velocity>();
    int count = 0;
    for (int i = 0; i < 100; ++i) {
        world.tick(0.05f);
    }
    for (const auto e : view) {
        const auto& p = view.get<const entity::Position>(e);
        CAPTURE(p.x, p.y, p.z);
        CHECK(p.y > 0.f);
        ++count;
    }
    CHECK(count == 20);
}

TEST_CASE("у кожного гравця й моба свій номер, і він не 1") {
    game::World world{1};
    const auto a = world.addPlayer({0.f, 16.f, 0.f});
    const auto b = world.addPlayer({0.f, 16.f, 0.f});
    const auto id = [&](entt::entity e) { return world.registry().get<entity::NetworkActor>(e).runtimeId; };
    CHECK(id(a) != id(b));
    CHECK(id(a) != 1);  // 1: гравець для самого себе
    world.setPosition(a, {5.f, 17.f, 5.f});
    CHECK(world.registry().get<entity::Position>(a).x == 5.f);
}

TEST_CASE("мечі не складаються в один слот") {
    constexpr auto SWORD = world::itemId("minecraft:iron_sword");
    Inventory inventory;
    CHECK(inventory.add(SWORD, 2) == 0);
    CHECK(inventory.at(0).count == 1);
    CHECK(inventory.at(1).count == 1);
    CHECK_FALSE(inventory.move(0, 1, 1));
}
