#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "Client.hpp"
#include "game/PlayerData.hpp"
#include "protocol/packets/CraftingDataPacket.hpp"
#include "protocol/packets/ItemStackRequestPacket.hpp"
#include "server/StackRequests.hpp"
#include "world/item/Items.hpp"
#include "world/item/Recipes.hpp"

using namespace gc;
using namespace gc::test;
using game::Inventory;
using protocol::StackAction;
using Type = protocol::StackAction::Type;

namespace {
    const auto LOG = world::itemId("minecraft:oak_log");
    const auto PLANKS = world::itemId("minecraft:oak_planks");
    const auto STICK = world::itemId("minecraft:stick");
    const auto TABLE = world::itemId("minecraft:crafting_table");
    constexpr std::uint8_t GRID = 13;
    constexpr std::uint8_t ALL = 12;
    constexpr std::uint8_t CREATED = 60;

    // номер першого рецепта, за яким виходить цей предмет
    std::uint64_t recipeFor(std::int16_t output) {
        const auto& all = world::recipes().all();
        const auto it = std::ranges::find(all, output, &world::Recipe::output);
        return static_cast<std::uint64_t>(it - all.begin()) + 1;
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

TEST_CASE("різні дошки змішуються в одному рецепті") {
    const auto BIRCH = world::itemId("minecraft:birch_planks");
    Inventory inventory;
    inventory.put(0, PLANKS, 3);
    inventory.put(1, BIRCH, 5);
    CHECK_FALSE(apply(inventory, {craft(TABLE, 1), consume(ALL, 0, 3), consume(ALL, 1, 2), take(5, 1)}));  // забагато
    REQUIRE(apply(inventory, {craft(TABLE, 2), consume(ALL, 0, 3), consume(ALL, 1, 5), take(5, 2)}));
    CHECK(inventory.at(0).empty());
    CHECK(inventory.at(1).empty());
    CHECK(inventory.at(5).count == 2);
}

TEST_CASE("книга рецептів читає малюнок") {
    world::RecipeBook book;
    book.shaped({"minecraft:iron_axe"}, {"II", "I|", " |"}, {{'I', "minecraft:iron_block"}, {'|', "minecraft:stick"}});
    const auto* recipe = book.find(1);
    REQUIRE(recipe);
    CHECK(recipe->width == 2);
    CHECK(recipe->height == 3);
    CHECK(recipe->count == 1);
    REQUIRE(recipe->input.size() == 6);
    CHECK(recipe->input[3].accepts(STICK));
    CHECK_FALSE(recipe->input[3].accepts(PLANKS));
    CHECK(recipe->input[4].empty());
    CHECK_FALSE(book.find(0));
    CHECK_FALSE(book.find(2));

    const world::Ingredient planks{world::Tag{"minecraft:planks"}};
    CHECK(planks.accepts(PLANKS));
    CHECK_FALSE(planks.accepts(LOG));
}

TEST_CASE("помилка в рецепті не проходить мовчки") {
    world::RecipeBook book;
    CHECK_THROWS_AS(book.shapeless({"minecraft:nothing"}, {"minecraft:stick"}), std::logic_error);
    CHECK_THROWS_AS(book.shapeless({"minecraft:stick"}, {"minecraft:nothing"}), std::logic_error);
    CHECK_THROWS_AS(book.shapeless({"minecraft:stick"}, {world::Tag{"minecraft:nothing"}}), std::logic_error);
    CHECK_THROWS_AS(book.shaped({"minecraft:stick"}, {"P"}, {{'S', "minecraft:stone"}}), std::logic_error);
    CHECK_THROWS_AS(book.shaped({"minecraft:stick"}, {"SS", "S"}, {{'S', "minecraft:stone"}}), std::logic_error);
    CHECK(book.all().empty());
}

TEST_CASE("рецепти з формою й без неї йдуть окремими списками") {
    BinaryWriter w;
    protocol::CraftingDataPacket{{{.input = {{.name = "a"}}, .output = STICK},
                                  {.width = 1, .height = 1, .input = {{.name = "t", .isTag = true}}, .output = STICK}}}
            .write(w);
    BinaryReader r{w.data()};
    CHECK(r.varuint() == 1);  // з формою
    CHECK(r.string() == "goodcore:2");
    CHECK(r.varint() == 1);
    CHECK(r.varint() == 1);
    CHECK(r.varuint() == 1);
    CHECK(r.varuint() == 1);
    CHECK(r.string() == "item_tag");
    CHECK(r.string() == "t");
    CHECK(r.varint() == 32767);
    CHECK(r.varint() == 1);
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
    CHECK_FALSE(apply(inventory, {craft(PLANKS, 1), take(5, 4)}));                      // нічого не витратив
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

    CHECK(world::items().blockOf(STICK) == 0);
    auto player = client.session->savedPlayer();
    player.inventory.put(0, STICK, 1);
    client.session->setPlayer(player);
    client.move({8.5f, 16.f, 8.5f});
    server.tick();
    client.take();
    client.click(10, 15, 8, 1, 0);
    server.tick();
    CHECK(shownBlocks(client.take()).empty());
}

TEST_CASE("клік по верстаку показує вікно, і двері збираються в сітці 3×3") {
    server::Server server;
    Client client;
    client.join(server);
    auto player = client.session->savedPlayer();
    player.inventory.put(0, TABLE, 1);
    player.inventory.put(1, PLANKS, 6);
    client.session->setPlayer(player);
    client.move({8.5f, 16.f, 8.5f});
    server.tick();
    client.click(10, 15, 8, 1, 0);  // ставимо
    server.tick();
    client.take();

    client.click(10, 16, 8, 1, 1);
    client.click(10, 16, 8, 1, 1);  // клієнт повторює клік, а вікно одне
    server.tick();
    const auto packets = client.take();
    CHECK(shownBlocks(packets).empty());  // дошки не поставилися
    std::vector<std::vector<std::uint8_t>> opened;
    for (const auto& packet : packets) {
        if (packet.id == PacketId::CONTAINER_OPEN) {
            opened.push_back({packet.body.begin(), packet.body.end()});
        }
    }
    REQUIRE(opened.size() == 1);
    CHECK(opened[0].at(0) == 1);  // вікно
    CHECK(opened[0].at(1) == 1);  // верстак

    BinaryWriter w;
    w.u8(1);
    w.u8(1);
    w.boolean(false);
    client.send(PacketId::CONTAINER_CLOSE, w);
    server.tick();
    CHECK(has(client.take(), PacketId::CONTAINER_CLOSE));
    client.click(10, 16, 8, 1, 1);
    server.tick();
    CHECK(has(client.take(), PacketId::CONTAINER_OPEN));  // відкривається знову
}

TEST_CASE("двері з сітки верстака, а забуте в ній повертається") {
    const auto DOOR = world::itemId("minecraft:wooden_door");
    Inventory inventory;
    for (int cell = 0; cell < 9; ++cell) {
        inventory.put(Inventory::GRID + 4 + cell, PLANKS, 1);
    }
    REQUIRE(apply(inventory, {craft(DOOR, 1), consume(GRID, 32, 1), consume(GRID, 33, 1), consume(GRID, 35, 1),
                              consume(GRID, 36, 1), consume(GRID, 38, 1), consume(GRID, 39, 1), take(0, 3)}));
    CHECK(inventory.at(0).id == DOOR);
    CHECK(inventory.at(0).count == 3);
    CHECK(inventory.returnItems());
    CHECK(inventory.at(1).id == PLANKS);
    CHECK(inventory.at(1).count == 3);
    CHECK_FALSE(apply(inventory, {{.type = Type::MOVE,
                                   .count = 1,
                                   .from = {.container = ALL, .slot = 1, .stackId = -1},
                                   .to = {.container = GRID, .slot = 41, .stackId = -1}}}));
}

TEST_CASE("дерев'яне кайло збирається з різних дощок, кам'яне з кругляка") {
    const auto BIRCH = world::itemId("minecraft:birch_planks");
    const auto COBBLESTONE = world::itemId("minecraft:cobblestone");
    const auto WOODEN = world::itemId("minecraft:wooden_pickaxe");
    const auto STONE = world::itemId("minecraft:stone_pickaxe");
    const auto fill = [](std::int16_t left, std::int16_t rest) {
        Inventory inventory;
        inventory.put(Inventory::GRID + 4, left, 1);
        inventory.put(Inventory::GRID + 5, rest, 1);
        inventory.put(Inventory::GRID + 6, rest, 1);
        inventory.put(Inventory::GRID + 8, STICK, 1);
        inventory.put(Inventory::GRID + 11, STICK, 1);
        return inventory;
    };
    const auto make = [](Inventory& inventory, std::int16_t output) {
        return apply(inventory, {craft(output, 1), consume(GRID, 32, 1), consume(GRID, 33, 1), consume(GRID, 34, 1),
                                 consume(GRID, 36, 1), consume(GRID, 39, 1), take(0, 1)});
    };
    auto wood = fill(BIRCH, PLANKS);
    REQUIRE(make(wood, WOODEN));
    CHECK(wood.at(0).id == WOODEN);
    CHECK(wood.at(0).damage == 0);
    CHECK_FALSE(wood.returnItems());  // сітка порожня

    auto stone = fill(COBBLESTONE, COBBLESTONE);
    CHECK_FALSE(make(stone, WOODEN));  // кругляк не дошки
    REQUIRE(make(stone, STONE));
    CHECK(stone.at(0).id == STONE);
}

TEST_CASE("рецепти інструментів: по одному на предмет і з правильного матеріалу") {
    const std::pair<std::string, std::string_view> materials[]{{"wooden", "minecraft:oak_planks"},
                                                               {"stone", "minecraft:cobblestone"},
                                                               {"golden", "minecraft:gold_ingot"},
                                                               {"iron", "minecraft:iron_ingot"},
                                                               {"diamond", "minecraft:diamond"}};
    const std::pair<std::string, int> kinds[]{{"pickaxe", 3}, {"axe", 3}, {"shovel", 1}, {"hoe", 2}};
    for (const auto& [material, from] : materials) {
        for (const auto& [kind, count] : kinds) {
            const auto name = "minecraft:" + material + "_" + kind;
            CAPTURE(name);
            int recipes = 0;
            for (const auto& recipe : world::recipes().all()) {
                if (recipe.output != world::itemId(name)) {
                    continue;
                }
                ++recipes;
                int used = 0;
                int sticks = 0;
                for (const auto& ingredient : recipe.input) {
                    used += !ingredient.empty() && ingredient.accepts(world::itemId(from));
                    sticks += !ingredient.empty() && ingredient.accepts(STICK);
                }
                CHECK(used == count);
                CHECK(sticks == 2);
            }
            CHECK(recipes == 1);
        }
    }
}
