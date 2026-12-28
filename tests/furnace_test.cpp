#include <catch2/catch_test_macros.hpp>
#include <map>
#include <memory>
#include <string>
#include <variant>
#include <vector>

#include "Client.hpp"
#include "Windows.hpp"
#include "game/Furnaces.hpp"
#include "server/StackRequests.hpp"
#include "storage/MemoryStore.hpp"
#include "world/ChunkCodec.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"
#include "world/item/Recipes.hpp"

using namespace gc;
using namespace gc::test;
using game::Furnaces;
using world::BlockStorage;
using world::Furnace;
using world::ItemStack;

namespace {
    const auto COLD = world::blockHash("minecraft:furnace", {{"minecraft:cardinal_direction", "east"}});
    const auto HOT = world::blockHash("minecraft:lit_furnace", {{"minecraft:cardinal_direction", "east"}});
    const auto SAND = world::itemId("minecraft:sand");
    const auto GLASS = world::itemId("minecraft:glass");
    const auto COAL = world::itemId("minecraft:coal");
    const auto STICK = world::itemId("minecraft:stick");
    constexpr core::BlockPos AT{10, 16, 8};
    constexpr int FUEL_SLOT = 24, INPUT_SLOT = 25, OUTPUT_SLOT = 26, IN_INVENTORY = 12;

    Furnace& furnaceAt(BlockStorage& blocks, core::BlockPos at = AT) {
        auto* entity = blocks.editEntity(at.x, at.y, at.z);
        REQUIRE(entity);
        return std::get<Furnace>(*entity);
    }

    void fill(Furnace& furnace, ItemStack input, ItemStack fuel) {
        furnace.slots[Furnace::INPUT] = input;
        furnace.slots[Furnace::FUEL] = fuel;
    }

    // світ і печі без сервера
    struct Bench {
        BlockStorage blocks{0};
        Furnaces furnaces;

        Bench() {
            REQUIRE(blocks.setBlock(AT.x, AT.y, AT.z, COLD));
        }
        void run(int ticks) {
            for (int i = 0; i < ticks; ++i) {
                furnaces.tick(blocks);
            }
        }
        std::int32_t block() const {
            return blocks.getBlock(AT.x, AT.y, AT.z);
        }
    };
}  // namespace

TEST_CASE("рецепти печі й паливо") {
    const auto result = [](std::string_view name) {
        const auto* recipe = world::recipes().smelting(world::items().find(name)->id);
        return recipe ? world::items().find(recipe->output)->name : "";
    };
    CHECK(result("minecraft:sand") == "minecraft:glass");
    CHECK(result("minecraft:raw_iron") == "minecraft:iron_ingot");
    CHECK(result("minecraft:oak_log") == "minecraft:charcoal");
    CHECK(result("minecraft:stripped_cherry_wood") == "minecraft:charcoal");
    CHECK(result("minecraft:crimson_stem").empty());
    CHECK(result("minecraft:stick").empty());
    CHECK(world::items().burnTime(COAL) == 1600);
    CHECK(world::items().burnTime(world::itemId("minecraft:oak_log")) == 300);
    CHECK(world::items().burnTime(SAND) == 0);
}

TEST_CASE("піч плавить, розпалюється й гасне") {
    Bench b;
    fill(furnaceAt(b.blocks), {.id = SAND, .count = 2}, {.id = COAL, .count = 1});
    b.furnaces.wake(AT);
    b.run(1);
    CHECK(b.block() == HOT);  // стан той самий, лице не повернулося
    auto& furnace = furnaceAt(b.blocks);
    CHECK(furnace.slots[Furnace::FUEL].empty());
    CHECK(furnace.burnLeft == 1600);
    CHECK(furnace.cooked == 1);

    b.run(198);
    CHECK(furnace.slots[Furnace::OUTPUT].empty());
    b.run(1);  // рівно 10 секунд
    CHECK(furnace.slots[Furnace::OUTPUT].id == GLASS);
    CHECK(furnace.slots[Furnace::OUTPUT].count == 1);
    CHECK(furnace.slots[Furnace::OUTPUT].stackId > 0);
    CHECK(furnace.slots[Furnace::INPUT].count == 1);

    b.run(200);
    CHECK(furnace.slots[Furnace::OUTPUT].count == 2);
    CHECK(furnace.slots[Furnace::INPUT] == ItemStack{});
    CHECK(b.block() == HOT);  // вугілля ще горить дарма
    b.run(1200);
    CHECK(b.block() == HOT);
    b.run(1);
    CHECK(b.block() == COLD);
    b.run(1);
    CHECK(b.furnaces.awake() == 0);
}

TEST_CASE("одне вугілля плавить вісім предметів, палички не вистачає й на один") {
    Bench b;
    fill(furnaceAt(b.blocks), {.id = SAND, .count = 64}, {.id = COAL, .count = 1});
    b.furnaces.wake(AT);
    b.run(3000);
    CHECK(furnaceAt(b.blocks).slots[Furnace::OUTPUT].count == 8);
    CHECK(b.furnaces.awake() == 0);

    fill(furnaceAt(b.blocks), {.id = SAND, .count = 1}, {.id = STICK, .count = 1});
    b.furnaces.wake(AT);
    b.run(100);
    CHECK(furnaceAt(b.blocks).cooked == 100);
    b.run(10);  // згасла: недороблене холоне вдвічі швидше
    CHECK(furnaceAt(b.blocks).cooked == 80);
    b.run(100);
    CHECK(furnaceAt(b.blocks).slots[Furnace::INPUT].count == 1);
    CHECK(b.furnaces.awake() == 0);

    // двох паличок поспіль досить, і між ними піч не блимає
    fill(furnaceAt(b.blocks), {.id = SAND, .count = 1}, {.id = STICK, .count = 2});
    b.blocks.takeChanges();
    b.furnaces.wake(AT);
    b.run(200);
    CHECK(furnaceAt(b.blocks).slots[Furnace::OUTPUT].count == 9);
    CHECK(b.blocks.takeChanges().size() == 1);
}

TEST_CASE("піч не марнує паливо") {
    Bench b;
    auto& furnace = furnaceAt(b.blocks);
    const auto coalLeft = [&] {
        b.furnaces.wake(AT);
        b.run(5);
        CHECK(b.furnaces.awake() == 0);
        return furnace.slots[Furnace::FUEL].count;
    };
    fill(furnace, {}, {.id = COAL, .count = 3});
    CHECK(coalLeft() == 3);  // плавити нічого
    fill(furnace, {.id = STICK, .count = 1}, {.id = COAL, .count = 3});
    CHECK(coalLeft() == 3);  // палички не плавляться
    fill(furnace, {.id = SAND, .count = 1}, {.id = COAL, .count = 3});
    furnace.slots[Furnace::OUTPUT] = {.id = STICK, .count = 1};
    CHECK(coalLeft() == 3);  // результат нікуди класти
    furnace.slots[Furnace::OUTPUT] = {.id = GLASS, .count = 64};
    CHECK(coalLeft() == 3);
}

TEST_CASE("недогоріла піч продовжує після перезапуску") {
    const auto store = std::make_shared<storage::MemoryStore>();
    auto chunk = world::ChunkSource{}.load(0, 0);
    chunk.setBlock(AT.x, AT.y, AT.z, HOT);
    Furnace furnace{.burnLeft = 1000, .burnTotal = 1600, .cooked = 150};
    fill(furnace, {.id = SAND, .count = 5}, {.id = COAL, .count = 2});
    chunk.setEntity(world::Chunk::cellAt(AT.x, AT.y, AT.z), furnace);
    store->put({{world::chunkKey(0, 0), world::packChunk(chunk)}});

    BlockStorage blocks{0, world::ChunkSource{store}};
    const auto& read = furnaceAt(blocks);
    CHECK(read.burnTotal == 1600);
    CHECK(read.slots[Furnace::FUEL].count == 2);
    Furnaces furnaces;
    for (int i = 0; i < 50; ++i) {
        furnaces.tick(blocks);  // будити не треба: чанк щойно завантажився
    }
    CHECK(furnaceAt(blocks).slots[Furnace::OUTPUT].count == 1);
    CHECK(furnaceAt(blocks).burnLeft == 950);

    // зламали, поки горіла
    blocks.setBlock(AT.x, AT.y, AT.z, world::airBlock());
    furnaces.tick(blocks);
    CHECK(furnaces.awake() == 0);
}

namespace {
    // останні числа вікна печі: 0 стрілка, 1 вогонь, 2 увесь вогонь
    std::map<int, int> windowData(const std::vector<Received>& packets) {
        std::map<int, int> data;
        for (const auto& packet : packets) {
            if (packet.id == PacketId::CONTAINER_SET_DATA) {
                auto r = packet.reader();
                CHECK(r.u8() == 1);
                const auto key = static_cast<int>(r.varint());
                data[key] = static_cast<int>(r.varint());
            }
        }
        return data;
    }
}  // namespace

TEST_CASE("піч на сервері: поставити, розпалити, забрати") {
    server::Server server;
    Client client;
    client.join(server);
    auto player = client.session->savedPlayer();
    player.mode = game::GameMode::SURVIVAL;
    player.inventory = {};
    player.inventory.put(0, world::itemId("minecraft:furnace"), 1);
    player.inventory.put(1, SAND, 3);
    player.inventory.put(2, COAL, 2);
    client.session->setPlayer(player);
    client.move({8.5f, 16.f, 8.5f});
    server.tick();
    client.click(AT.x, AT.y - 1, AT.z, 1, 0);
    server.tick();
    client.take();

    client.click(AT.x, AT.y, AT.z, 1, 5);
    server.tick();
    bool opened = false;
    for (const auto& packet : client.take()) {
        if (packet.id == PacketId::CONTAINER_OPEN) {
            auto r = packet.reader();
            CHECK(r.u8() == 1);
            CHECK(r.u8() == 2);  // тип вікна: піч
            opened = true;
        }
        CHECK(packet.id != PacketId::BLOCK_EVENT);  // кришки в печі немає
    }
    CHECK(opened);

    // у слот результату класти не можна
    request(client, 1, 1, {IN_INVENTORY, 1}, {OUTPUT_SLOT, 2});
    server.tick();
    CHECK_FALSE(accepted(client.take()));

    request(client, 1, 3, {IN_INVENTORY, 1}, {INPUT_SLOT, 0});
    server.tick();
    CHECK(accepted(client.take()));
    request(client, 1, 1, {IN_INVENTORY, 2}, {FUEL_SLOT, 1});
    server.tick();
    server.tick();
    const auto lit = client.take();
    CHECK(windowData(lit).at(1) > 1590);
    CHECK(windowData(lit).at(2) == 1600);
    const auto blocks = shownBlocks(lit);
    REQUIRE(blocks.size() == 1);
    CHECK(client.session->container());  // розпалювання не закриває вікна

    // вікно закрите, а піч працює
    closeWindow(client, 1);
    for (int i = 0; i < 210; ++i) {
        server.tick();
    }
    CHECK(windowData(client.take()).empty());
    client.click(AT.x, AT.y, AT.z, 1, 5);
    server.tick();
    client.take();
    request(client, 1, 1, {OUTPUT_SLOT, 2}, {IN_INVENTORY, 8});
    server.tick();
    CHECK(accepted(client.take()));
    CHECK(client.session->player().inventory().at(8).id == GLASS);

    // двоє дивляться в одну піч, один її ламає: вікно закривається, усе випадає
    Client second{"Другий"};
    second.join(server);
    auto other = second.session->savedPlayer();
    other.mode = game::GameMode::CREATIVE;
    second.session->setPlayer(other);
    second.move({8.5f, 16.f, 8.5f});
    server.tick();
    second.click(AT.x, AT.y, AT.z, 1, 5);
    server.tick();
    server.tick();
    CHECK(second.session->container());
    CHECK(windowData(second.take()).at(2) == 1600);
    second.breakBlock(AT.x, AT.y, AT.z);
    server.tick();
    server.tick();
    CHECK_FALSE(client.session->container());
    CHECK_FALSE(second.session->container());
    int dropped = 0;
    for (const auto& packet : client.take()) {
        dropped += packet.id == PacketId::ADD_ITEM_ACTOR;
    }
    CHECK(dropped == 1);  // лишився тільки пісок: скло забрали, вугілля згоріло
}

TEST_CASE("рецепти печі не можна крафтити руками") {
    std::uint64_t number = 0;
    for (std::size_t i = 0; i < world::recipes().all().size(); ++i) {
        if (world::recipes().all()[i].station == world::Station::FURNACE) {
            number = i + 1;
        }
    }
    REQUIRE(number > 0);
    game::Inventory inventory;
    inventory.put(0, world::itemId("minecraft:oak_log"), 1);
    protocol::StackRequest request{.id = -1};
    request.actions.push_back({.type = protocol::StackAction::Type::CRAFT, .count = 1, .recipeId = number});
    request.actions.push_back({.type = protocol::StackAction::Type::CONSUME,
                               .count = 1,
                               .from = {.container = 12, .slot = 0, .stackId = -1}});
    request.actions.push_back({.type = protocol::StackAction::Type::MOVE,
                               .count = 1,
                               .from = {.container = 60, .slot = 50, .stackId = -1},
                               .to = {.container = 12, .slot = 1, .stackId = -1}});
    CHECK_FALSE(server::applyRequest(inventory, request, false).ok);
}
