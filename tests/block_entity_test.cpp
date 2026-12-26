#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <string>
#include <variant>
#include <vector>

#include "Client.hpp"
#include "game/Placement.hpp"
#include "protocol/packets/BlockActorDataPacket.hpp"
#include "server/ChunkEncoder.hpp"
#include "storage/MemoryStore.hpp"
#include "world/ChunkCodec.hpp"
#include "world/ChunkSaver.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"

using namespace gc;
using namespace gc::test;
using world::BlockStorage;
using world::Container;

namespace {
    const auto CHEST = world::blockHash("minecraft:chest", {{"minecraft:cardinal_direction", "south"}});
    const auto CHEST_NORTH = world::blockHash("minecraft:chest", {{"minecraft:cardinal_direction", "north"}});
    constexpr auto STICK = world::itemId("minecraft:stick");
    constexpr auto AXE = world::itemId("minecraft:iron_axe");

    Container& chestAt(BlockStorage& blocks, int x, int y, int z) {
        auto* entity = blocks.editEntity(x, y, z);
        REQUIRE(entity);
        return std::get<Container>(*entity);
    }
}  // namespace

TEST_CASE("дані скрині з'являються й зникають разом із блоком") {
    BlockStorage blocks{1};
    CHECK(blocks.entity(-3, 20, 5) == nullptr);
    REQUIRE(blocks.setBlock(-3, 20, 5, CHEST));
    CHECK(chestAt(blocks, -3, 20, 5).slots.size() == 27);
    chestAt(blocks, -3, 20, 5).slots[4] = {.id = STICK, .count = 7};

    blocks.setBlock(-3, 20, 5, CHEST_NORTH);  // той самий блок, лише повернувся
    CHECK(chestAt(blocks, -3, 20, 5).slots[4].count == 7);
    CHECK(blocks.entity(-3, 21, 5) == nullptr);
    CHECK(blocks.entity(-3, 1000, 5) == nullptr);
    CHECK(blocks.entity(5000, 20, 5) == nullptr);
    CHECK(blocks.editEntity(5000, 20, 5) == nullptr);

    blocks.setBlock(-3, 20, 5, world::blocks::STONE.hash);
    CHECK(blocks.entity(-3, 20, 5) == nullptr);
    blocks.setBlock(-3, 20, 5, CHEST);
    CHECK(chestAt(blocks, -3, 20, 5).slots[4].empty());  // нова скриня порожня
}

TEST_CASE("сусідні скрині не плутаються") {
    BlockStorage blocks{0};
    for (int i = 255; i >= 0; --i) {
        blocks.setBlock(i % 16, 20 + i % 3, i / 16, CHEST);
        chestAt(blocks, i % 16, 20 + i % 3, i / 16).slots[0] = {.id = STICK, .count = 1, .stackId = i};
    }
    for (int i = 0; i < 256; ++i) {
        CHECK(chestAt(blocks, i % 16, 20 + i % 3, i / 16).slots[0].stackId == i);
    }
    CHECK(blocks.chunk(0, 0)->entities().size() == 256);
    for (const int y : {-64, 0, 319}) {
        const auto [x, height, z] = world::Chunk::positionOf(world::Chunk::cellAt(15, y, 3));
        CHECK(x == 15);
        CHECK(height == y);
        CHECK(z == 3);
    }
}

TEST_CASE("вміст скрині переживає перезапуск") {
    const auto store = std::make_shared<storage::MemoryStore>();
    {
        BlockStorage blocks{0, world::ChunkSource{store}};
        tf::Executor executor{1};
        world::ChunkSaver saver{store};
        const auto save = [&] {
            saver.update(executor, blocks);
            executor.wait_for_all();
            saver.update(executor, blocks);
        };
        blocks.setBlock(1, 20, 2, CHEST);
        save();
        // змінився лише вміст, але чанк усе одно треба записати
        chestAt(blocks, 1, 20, 2).slots[26] = {.id = AXE, .count = 1, .stackId = 5, .damage = 42};
        save();
    }
    const BlockStorage again{0, world::ChunkSource{store}};
    const auto* entity = again.entity(1, 20, 2);
    REQUIRE(entity);
    const auto& slots = std::get<Container>(*entity).slots;
    REQUIRE(slots.size() == 27);
    CHECK(slots[0].empty());
    CHECK(slots[26].id == AXE);
    CHECK(slots[26].count == 1);
    CHECK(slots[26].damage == 42);
}

TEST_CASE("чанк старої версії читається, а зіпсована скриня ні") {
    world::Chunk chunk{world::airBlock()};
    auto old = world::packChunk(chunk);
    old[0] = 1;
    old.pop_back();  // у версії 1 кількості блок-сутностей не було
    CHECK(world::unpackChunk(old).entities().empty());

    chunk.setEntity(world::Chunk::cellAt(1, 2, 3), Container{std::vector<world::ItemStack>(27)});
    auto bytes = world::packChunk(chunk);
    CHECK(world::unpackChunk(bytes).entities().size() == 1);
    bytes.pop_back();
    CHECK_THROWS(world::unpackChunk(bytes));
}

TEST_CASE("чанк розповідає клієнту про скрині") {
    world::Chunk chunk{world::airBlock()};
    const auto before = server::encodeChunk(chunk, -1, 2);
    chunk.setEntity(world::Chunk::cellAt(3, 20, 4), Container{});
    const auto after = server::encodeChunk(chunk, -1, 2);

    BinaryWriter expected;
    protocol::writeBlockEntity(expected, "Chest", -13, 20, 36);
    CHECK(std::vector(after.begin() + static_cast<std::ptrdiff_t>(before.size()), after.end()) == expected.data());
}

TEST_CASE("скриня стає лицем до гравця") {
    server::Server server;
    Client client;
    client.join(server);
    auto player = client.session->player();
    player.inventory.put(0, world::itemId("minecraft:chest"), 1);
    client.session->setPlayer(player);
    client.move({8.5f, 16.f, 8.5f});  // дивиться на південь
    server.tick();
    client.take();

    client.click(8, 15, 11, 1, 0);
    server.tick();
    server.tick();
    const auto placed = client.take();
    CHECK(shownBlocks(placed) == std::vector<ShownBlock>{{8, 16, 11, CHEST_NORTH}});
    CHECK(has(placed, PacketId::BLOCK_ACTOR_DATA));
}

TEST_CASE("зламана скриня віддає все, що в ній було") {
    const auto store = std::make_shared<storage::MemoryStore>();
    auto chunk = world::ChunkSource{}.load(0, 0);
    chunk.setBlock(10, 16, 8, CHEST);
    Container container{std::vector<world::ItemStack>(27)};
    container.slots[3] = {.id = STICK, .count = 9};
    container.slots[20] = {.id = AXE, .count = 1, .damage = 7};
    chunk.setEntity(world::Chunk::cellAt(10, 16, 8), container);
    store->put({{world::chunkKey(0, 0), world::packChunk(chunk)}});

    server::Server server{store};
    Client client;
    client.join(server);
    client.move({8.5f, 16.f, 8.5f});
    server.tick();
    client.take();
    client.breakBlock(10, 16, 8);
    server.tick();
    server.tick();
    const auto packets = client.take();
    CHECK(shownBlocks(packets) == std::vector<ShownBlock>{{10, 16, 8, world::airBlock()}});
    CHECK(countOf(packets, PacketId::ADD_ITEM_ACTOR) == 2);  // палички й сокира
}
