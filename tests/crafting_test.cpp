#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <string>
#include <vector>

#include "Client.hpp"
#include "game/PlayerData.hpp"
#include "protocol/packets/ItemStackRequestPacket.hpp"
#include "server/StackRequests.hpp"
#include "world/item/Recipes.hpp"

using namespace gc;
using namespace gc::test;
using game::Inventory;
using protocol::StackAction;
using Type = protocol::StackAction::Type;

namespace {
    constexpr auto LOG = world::itemId("minecraft:oak_log");
    constexpr auto PLANKS = world::itemId("minecraft:oak_planks");
    constexpr auto STICK = world::itemId("minecraft:stick");
    constexpr auto TABLE = world::itemId("minecraft:crafting_table");
    constexpr std::uint8_t GRID = 13;
    constexpr std::uint8_t ALL = 12;
    constexpr std::uint8_t CREATED = 60;

    // номер першого рецепта, за яким виходить цей предмет
    std::uint64_t recipeFor(std::int16_t output) {
        const auto it = std::ranges::find(world::RECIPES, output, &world::Recipe::output);
        return static_cast<std::uint64_t>(it - world::RECIPES.begin()) + 1;
    }

    StackAction craft(std::int16_t output, int times) {
        return {.type = Type::CRAFT, .count = times, .recipeId = recipeFor(output)};
    }
    StackAction consume(std::uint8_t container, std::uint8_t slot, int count) {
        return {.type = Type::CONSUME, .count = count, .from = {.container = container, .slot = slot, .stackId = -1}};
    }
    StackAction take(std::uint8_t slot, int count) {
        return {.type = Type::MOVE,
                .count = count,
                .from = {.container = CREATED, .slot = 50, .stackId = -1},
                .to = {.container = ALL, .slot = slot, .stackId = -1}};
    }

    bool apply(Inventory& inventory, std::vector<StackAction> actions) {
        return server::applyRequest(inventory, {.id = -1, .actions = std::move(actions)}, false).ok;
    }
}  // namespace

TEST_CASE("колода з сітки стає чотирма дошками") {
    Inventory inventory;
    inventory.put(0, LOG, 3);
    REQUIRE(apply(inventory, {{.type = Type::MOVE,
                               .count = 1,
                               .from = {.container = ALL, .slot = 0, .stackId = -1},
                               .to = {.container = GRID, .slot = 28, .stackId = -1}}}));
    CHECK(inventory.at(Inventory::GRID).id == LOG);

    REQUIRE(apply(inventory, {craft(PLANKS, 1), consume(GRID, 28, 1), take(5, 4)}));
    CHECK(inventory.at(Inventory::GRID).empty());
    CHECK(inventory.at(0).count == 2);
    CHECK(inventory.at(5).id == PLANKS);
    CHECK(inventory.at(5).count == 4);
    CHECK(inventory.at(Inventory::CREATED).empty());
}

TEST_CASE("верстак збирається з чотирьох клітинок") {
    Inventory inventory;
    for (int i = 0; i < 4; ++i) {
        inventory.put(Inventory::GRID + i, PLANKS, 2);
    }
    REQUIRE(apply(inventory, {craft(TABLE, 1), consume(GRID, 28, 1), consume(GRID, 29, 1), consume(GRID, 30, 1),
                              consume(GRID, 31, 1), take(0, 1)}));
    CHECK(inventory.at(0).id == TABLE);
    CHECK(inventory.at(Inventory::GRID + 3).count == 1);
}

TEST_CASE("результат, більший за стак, забирають частинами") {
    Inventory inventory;
    inventory.put(0, LOG, 64);
    REQUIRE(apply(inventory, {craft(PLANKS, 64), consume(ALL, 0, 64), take(0, 64), take(1, 64), take(2, 40),
                              take(3, 64), take(4, 24)}));
    CHECK(inventory.at(0).id == PLANKS);
    CHECK(inventory.at(2).count == 40);
    CHECK(inventory.at(4).count == 24);
}

TEST_CASE("нечесний або незавершений крафт нічого не міняє") {
    Inventory inventory;
    inventory.put(0, LOG, 5);
    inventory.put(1, world::itemId("minecraft:dirt"), 5);
    CHECK_FALSE(apply(inventory, {craft(PLANKS, 1), take(5, 4)}));  // нічого не витратив
    CHECK_FALSE(apply(inventory, {craft(PLANKS, 1), consume(ALL, 1, 1), take(5, 4)}));  // не той предмет
    CHECK_FALSE(apply(inventory, {craft(PLANKS, 2), consume(ALL, 0, 1), take(5, 8)}));  // замало
    CHECK_FALSE(apply(inventory, {craft(PLANKS, 1), consume(ALL, 0, 2), take(5, 4)}));  // забагато
    CHECK_FALSE(apply(inventory, {craft(PLANKS, 1), consume(ALL, 0, 1), take(5, 5)}));  // бере зайве
    CHECK_FALSE(apply(inventory, {craft(PLANKS, 1), consume(ALL, 0, 1), take(5, 3)}));  // одна дошка зникла б
    CHECK_FALSE(apply(inventory, {craft(PLANKS, 0), take(5, 4)}));
    CHECK_FALSE(apply(inventory, {consume(ALL, 0, 1)}));  // витрата без рецепта
    CHECK_FALSE(apply(inventory, {{.type = Type::CRAFT, .count = 1, .recipeId = 9999}}));
    CHECK_FALSE(apply(inventory, {{.type = Type::CRAFT, .count = 1, .recipeId = 0}}));
    CHECK(inventory.at(0).count == 5);
    CHECK(inventory.at(1).count == 5);
    CHECK(inventory.at(5).empty());
}

TEST_CASE("сітка не губиться: закриття, збереження й смерть") {
    Inventory inventory;
    inventory.put(Inventory::GRID + 2, LOG, 7);

    game::PlayerData player;
    player.inventory = inventory;
    CHECK(game::unpackPlayer(game::packPlayer(player)).inventory.at(0).count == 7);

    auto dying = inventory;
    dying.dropAll();
    CHECK(dying.at(Inventory::GRID + 2).empty());
    CHECK(dying.takeDropped().size() == 1);

    CHECK(inventory.returnItems());
    CHECK(inventory.at(0).count == 7);
    CHECK_FALSE(inventory.returnItems());
}

TEST_CASE("запит на крафт читається з байтів, з книги рецептів теж") {
    BinaryWriter w;
    w.varuint(1);
    w.varint(-3);
    w.varuint(3);
    w.varuint(10);  // з сітки
    w.u8(10);
    w.varuint(5);
    w.u8(2);
    w.varuint(5);  // витратити
    w.u8(5);
    w.u8(2);
    w.u8(GRID);
    w.boolean(false);
    w.u8(28);
    w.i32(41);
    w.varuint(11);  // з книги: далі складники трьох видів
    w.u8(11);
    w.varuint(6);
    w.u8(3);
    w.varuint(3);
    w.varuint(0);
    w.u8(0);
    w.le(std::uint16_t{0});
    w.varuint(1);
    w.u8(1);
    w.string("minecraft:oak_planks");
    w.varint(0);
    w.le(std::uint16_t{2});
    w.varuint(3);
    w.u8(3);
    w.string("minecraft:planks");
    w.le(std::uint16_t{2});
    w.varuint(0);
    w.i32(0);

    BinaryReader r{w.data()};
    protocol::ItemStackRequestPacket packet;
    packet.read(r);
    CHECK(r.remaining() == 0);
    const auto& request = packet.requests().at(0);
    REQUIRE(request.supported);
    REQUIRE(request.actions.size() == 3);
    CHECK(request.actions[0].type == Type::CRAFT);
    CHECK(request.actions[0].recipeId == 5);
    CHECK(request.actions[0].count == 2);
    CHECK(request.actions[1].type == Type::CONSUME);
    CHECK(request.actions[1].from.stackId == 41);
    CHECK(request.actions[2].recipeId == 6);
    CHECK(request.actions[2].count == 3);
}

TEST_CASE("при вході приходять рецепти, а паличку не поставити") {
    server::Server server;
    Client client;
    client.join(server);
    CHECK(has(client.take(), PacketId::CRAFTING_DATA));

    const auto* stick = world::findItem(STICK);
    REQUIRE(stick);
    CHECK(stick->block == 0);
    auto player = client.session->player();
    player.inventory.put(0, STICK, 1);
    client.session->setPlayer(player);
    client.move({8.5f, 16.f, 8.5f});
    server.tick();
    client.take();
    client.click(10, 15, 8, 1, 0);
    server.tick();
    CHECK(shownBlocks(client.take()).empty());
}
