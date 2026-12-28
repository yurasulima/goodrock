#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <string>
#include <variant>
#include <vector>

#include "Client.hpp"
#include "StarterKit.hpp"
#include "Windows.hpp"
#include "game/BlockBreak.hpp"
#include "game/Containers.hpp"
#include "server/ChunkEncoder.hpp"
#include "storage/MemoryStore.hpp"
#include "world/ChunkCodec.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"

using namespace gc;
using namespace gc::test;

namespace {
    const auto CHEST = world::blockHash("minecraft:ender_chest", {{"minecraft:cardinal_direction", "south"}});
    const auto STICK = world::itemId("minecraft:stick");
    constexpr int X = 10, Y = 16, Z = 8;
    constexpr int FAR_X = 7;  // друга ендер-скриня в тому ж світі
    constexpr int IN_CHEST = 7, IN_INVENTORY = 12;

    std::shared_ptr<storage::MemoryStore> worldWithChests() {
        const auto store = std::make_shared<storage::MemoryStore>();
        auto chunk = world::ChunkSource{}.load(0, 0);
        for (const int x : {X, FAR_X}) {
            chunk.setBlock(x, Y, Z, CHEST);
            chunk.setEntity(world::Chunk::cellAt(x, Y, Z), world::EnderChest{});
        }
        store->put({{world::chunkKey(0, 0), world::packChunk(chunk)}});
        return store;
    }

    // у виживанні, з 9 паличками в першому слоті
    void enter(server::Server& server, Client& client) {
        client.join(server);
        auto player = client.session->savedPlayer();
        player.mode = game::GameMode::SURVIVAL;
        player.inventory = {};
        player.inventory.put(0, STICK, 9);
        client.session->setPlayer(player);
        client.move({8.5f, 16.f, 8.5f});
        server.tick();
        client.take();
    }

    void open(server::Server& server, Client& client, int x = X) {
        client.click(x, Y, Z, 1, 5);
        server.tick();
    }

    std::vector<std::string> sounds(const std::vector<Received>& packets) {
        std::vector<std::string> result;
        for (const auto& packet : packets) {
            if (packet.id == PacketId::LEVEL_SOUND) {
                result.emplace_back(packet.reader().string());
            }
        }
        return result;
    }

    int countIn(const Client& client, int slot) {
        return client.session->player().enderChest().at(static_cast<std::size_t>(slot)).count;
    }
}  // namespace

TEST_CASE("ендер-скриня: у двох гравців різні предмети, хоч скриня одна") {
    server::Server server{worldWithChests()};
    Client first{"Перший", "1"}, second{"Другий", "2"};
    enter(server, first);
    enter(server, second);
    open(server, first);
    CHECK(sounds(first.take()) == std::vector<std::string>{"enderchest.open"});
    open(server, second);
    CHECK(sounds(second.take()) == std::vector<std::string>{"enderchest.open"});  // чув, як відкрив перший

    request(first, 1, 4, {IN_INVENTORY, 0}, {IN_CHEST, 3});
    server.tick();
    CHECK(accepted(first.take()));
    CHECK(countIn(first, 3) == 4);
    CHECK(countIn(second, 3) == 0);
    CHECK(countOf(second.take(), PacketId::INVENTORY_SLOT) == 0);  // другому про це не кажуть

    request(second, 1, 4, {IN_CHEST, 3}, {IN_INVENTORY, 1});  // чужого не взяти
    server.tick();
    CHECK_FALSE(accepted(second.take()));

    closeWindow(first, 1);
    server.tick();
    CHECK(sounds(second.take()).empty());  // другий ще дивиться
    closeWindow(second, 1);
    server.tick();
    CHECK(sounds(first.take()) == std::vector<std::string>{"enderchest.closed"});
}

TEST_CASE("ендер-скриня: предмети ті самі в іншій скрині й після перезапуску") {
    const auto store = worldWithChests();
    {
        server::Server server{store};
        Client client{"Перший", "1"};
        enter(server, client);
        open(server, client);
        request(client, 1, 4, {IN_INVENTORY, 0}, {IN_CHEST, 26});
        server.tick();
        closeWindow(client, 1);
        server.tick();
        client.take();

        open(server, client, FAR_X);
        CHECK(client.session->container() == game::ContainerBlocks{.left = {FAR_X, Y, Z}, .right = {}});
        request(client, 1, 1, {IN_CHEST, 26}, {IN_INVENTORY, 5});
        server.tick();
        CHECK(accepted(client.take()));
        server.stop();
    }
    server::Server server{store};
    Client client{"Перший", "1"};
    client.join(server);
    CHECK(countIn(client, 26) == 3);
    client.move({8.5f, 16.f, 8.5f});
    server.tick();
    open(server, client);
    CHECK(client.session->container());  // сама скриня теж збереглася
}

TEST_CASE("ендер-скриня: зламати можна, а предмети лишаються в гравця") {
    server::Server server{worldWithChests()};
    Client client{"Перший", "1"};
    enter(server, client);
    open(server, client);
    request(client, 1, 9, {IN_INVENTORY, 0}, {IN_CHEST, 0});
    server.tick();

    auto player = client.session->savedPlayer();
    player.mode = game::GameMode::CREATIVE;
    client.session->setPlayer(player);
    client.breakBlock(X, Y, Z);
    server.tick();
    server.tick();
    const auto packets = client.take();
    CHECK(countOf(packets, PacketId::ADD_ITEM_ACTOR) == 0);
    CHECK_FALSE(client.session->container());
    CHECK(countIn(client, 0) == 9);

    request(client, 1, 9, {IN_CHEST, 0}, {IN_INVENTORY, 0});  // вікна вже немає
    server.tick();
    CHECK_FALSE(accepted(client.take()));
}

TEST_CASE("ендер-скриня: після смерті предмети на місці") {
    auto data = test::playerWithBlocks();
    data.enderChest[2] = {.id = STICK, .count = 5};
    game::Player player{data};
    player.hurt(game::MAX_HEALTH);
    player.inventory().dropAll();
    CHECK(player.data().enderChest[2].count == 5);
    player.revive();
    CHECK(player.enderChest()[2].count == 5);
}

TEST_CASE("ендер-скриня: киркою випадає вісім обсидіанів, рукою нічого") {
    game::World world{1};
    const auto dropped = [&](const world::Tool* tool) {
        game::dropLoot(world, {X, Y, Z}, CHEST, tool);
        int count = 0;
        for (const auto& command : world.commands().take()) {
            if (const auto* spawn = std::get_if<game::SpawnItem>(&command)) {
                CHECK(spawn->item.id == world::itemId("minecraft:obsidian"));
                count += spawn->item.count;
            }
        }
        return count;
    };
    CHECK(dropped(world::items().toolOf(world::itemId("minecraft:wooden_pickaxe"))) == 8);
    CHECK(dropped(nullptr) == 0);
}

TEST_CASE("ендер-скрині поруч не зростаються, а клієнт знає їх на ім'я") {
    world::BlockStorage blocks{1};
    for (const int x : {5, 6}) {
        REQUIRE(blocks.setBlock(x, 100, 5, CHEST));
        game::joinChest(blocks, {x, 100, 5});
    }
    CHECK(game::containerAt(blocks, {5, 100, 5}) == game::ContainerBlocks{.left = {5, 100, 5}, .right = {}});
    CHECK(game::isEnderChest(blocks, {5, 100, 5}));
    CHECK_FALSE(game::isEnderChest(blocks, {5, 101, 5}));
    CHECK(server::nameOf(*blocks.entity(5, 100, 5)) == "EnderChest");
}

TEST_CASE("ендер-скриня: запис гравця без неї читається з порожньою") {
    auto player = test::playerWithBlocks();
    player.enderChest[7] = {.id = STICK, .count = 3};
    auto data = game::packPlayer(player);
    CHECK(game::unpackPlayer(data).enderChest[7].count == 3);

    // версія 5: тоді ні скрині, ні мап ще не було
    const auto plain = test::playerWithBlocks();
    core::BinaryWriter old;
    old.u8(5);
    old.vec3(plain.position);
    old.f32(plain.pitch);
    old.f32(plain.yaw);
    for (int slot = 0; slot < game::Inventory::SLOTS; ++slot) {
        old.varint(plain.inventory.at(slot).id);
        old.u8(plain.inventory.at(slot).count);
        old.varuint(plain.inventory.at(slot).damage);
    }
    old.u8(static_cast<std::uint8_t>(plain.mode));
    old.u8(static_cast<std::uint8_t>(plain.health));
    old.u8(static_cast<std::uint8_t>(plain.hunger.food));
    old.f32(plain.hunger.saturation);
    const auto read = game::unpackPlayer(old.data());
    CHECK(read.hunger.food == game::Hunger::MAX);
    CHECK(read.inventory.at(0).id == 1);
    CHECK(read.enderChest[7].empty());
}
