#include <catch2/catch_test_macros.hpp>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "Client.hpp"
#include "game/Chests.hpp"
#include "storage/MemoryStore.hpp"
#include "world/ChunkCodec.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"

using namespace gc;
using namespace gc::test;

namespace {
    const auto CHEST = world::blockHash("minecraft:chest", {{"minecraft:cardinal_direction", "south"}});
    constexpr auto STICK = world::itemId("minecraft:stick");
    constexpr auto AXE = world::itemId("minecraft:iron_axe");
    constexpr int X = 10, Y = 16, Z = 8;
    constexpr int IN_CHEST = 7, IN_INVENTORY = 12, ON_CURSOR = 59;

    struct Slot {
        int container, slot;
        std::int32_t stackId = -1;
    };

    void writeSlot(BinaryWriter& w, const Slot& slot) {
        w.u8(static_cast<std::uint8_t>(slot.container));
        w.boolean(false);
        w.u8(static_cast<std::uint8_t>(slot.slot));
        w.i32(slot.stackId);
    }

    // kind 1: перекласти count штук, 2: поміняти місцями, 3: викинути
    void request(Client& client, int kind, int count, const Slot& from, const Slot& to = {0, 0}) {
        BinaryWriter w;
        w.varuint(1);
        w.varint(-1);  // номер запиту
        w.varuint(1);
        w.varuint(static_cast<std::uint64_t>(kind));
        w.u8(static_cast<std::uint8_t>(kind));
        if (kind != 2) {
            w.u8(static_cast<std::uint8_t>(count));
        }
        writeSlot(w, from);
        if (kind == 3) {
            w.boolean(false);
        } else {
            writeSlot(w, to);
        }
        w.varuint(0);
        w.i32(0);
        client.send(PacketId::ITEM_STACK_REQUEST, w);
    }

    void closeWindow(Client& client, int window) {
        BinaryWriter w;
        w.u8(static_cast<std::uint8_t>(window));
        w.u8(0);
        w.boolean(false);
        client.send(PacketId::CONTAINER_CLOSE, w);
    }

    bool accepted(const std::vector<Received>& packets) {
        for (const auto& packet : packets) {
            if (packet.id == PacketId::ITEM_STACK_RESPONSE) {
                auto r = packet.reader();
                r.varuint();
                return r.u8() == 0;
            }
        }
        FAIL("відповіді немає");
        return false;
    }

    // події кришки: 1 відкрилась, 0 закрилась
    std::vector<int> lids(const std::vector<Received>& packets) {
        std::vector<int> result;
        for (const auto& packet : packets) {
            if (packet.id == PacketId::BLOCK_EVENT) {
                auto r = packet.reader();
                CHECK(r.varint() == X);
                CHECK(r.varint() == Y);
                CHECK(r.varint() == Z);
                CHECK(r.varint() == 1);
                result.push_back(static_cast<int>(r.varint()));
            }
        }
        return result;
    }

    // світ із однією скринею: 9 паличок у слоті 3, зношена сокира в 20
    std::shared_ptr<storage::MemoryStore> worldWithChest() {
        const auto store = std::make_shared<storage::MemoryStore>();
        auto chunk = world::ChunkSource{}.load(0, 0);
        chunk.setBlock(X, Y, Z, CHEST);
        world::Container container{std::vector<world::ItemStack>(27)};
        container.slots[3] = {.id = STICK, .count = 9};
        container.slots[20] = {.id = AXE, .count = 1, .damage = 7};
        chunk.setEntity(world::Chunk::cellAt(X, Y, Z), container);
        store->put({{world::chunkKey(0, 0), world::packChunk(chunk)}});
        return store;
    }

    void enter(server::Server& server, Client& client) {
        client.join(server);
        auto player = client.session->player();
        player.mode = game::GameMode::SURVIVAL;
        player.inventory = {};
        client.session->setPlayer(player);
        client.move({8.5f, 16.f, 8.5f});
        server.tick();
        client.take();
    }

    void open(server::Server& server, Client& client) {
        client.click(X, Y, Z, 1, 0);
        server.tick();
    }
}  // namespace

TEST_CASE("клік відкриває скриню і показує її вміст") {
    server::Server server{worldWithChest()};
    Client client;
    enter(server, client);
    open(server, client);
    CHECK(client.session->chest() == game::Chest{.left = {X, Y, Z}, .right = {}});

    const auto packets = client.take();
    CHECK(lids(packets) == std::vector{1});
    bool shown = false;
    for (const auto& packet : packets) {
        auto r = packet.reader();
        if (packet.id == PacketId::CONTAINER_OPEN) {
            CHECK(r.u8() == 1);
            CHECK(r.u8() == 0);  // тип вікна: скриня
        }
        if (packet.id == PacketId::INVENTORY_CONTENT && r.varuint() == 1) {
            CHECK(r.varuint() == 27);
            shown = true;
        }
    }
    CHECK(shown);

    closeWindow(client, 1);
    server.tick();
    CHECK(lids(client.take()) == std::vector{0});
    CHECK_FALSE(client.session->chest());
}

TEST_CASE("предмети ходять між скринею та інвентарем") {
    const auto store = worldWithChest();
    server::Server server{store};
    Client client;
    enter(server, client);
    open(server, client);
    client.take();

    request(client, 1, 4, {IN_CHEST, 3}, {IN_INVENTORY, 10});
    server.tick();
    CHECK(accepted(client.take()));
    CHECK(client.session->inventory().at(10).count == 4);

    request(client, 1, 1, {IN_CHEST, 20}, {IN_INVENTORY, 11});
    server.tick();
    CHECK(accepted(client.take()));
    CHECK(client.session->inventory().at(11).damage == 7);  // зношеність не губиться

    request(client, 2, 0, {IN_INVENTORY, 11}, {IN_CHEST, 3});  // поміняти місцями
    server.tick();
    CHECK(accepted(client.take()));
    CHECK(client.session->inventory().at(11).count == 5);

    request(client, 1, 1, {IN_CHEST, 3}, {IN_CHEST, 27});  // такого слота немає
    server.tick();
    CHECK_FALSE(accepted(client.take()));

    // викинути просто зі скрині
    request(client, 3, 1, {IN_CHEST, 3});
    server.tick();
    server.tick();
    const auto packets = client.take();
    CHECK(accepted(packets));
    CHECK(countOf(packets, PacketId::ADD_ITEM_ACTOR) == 1);
}

TEST_CASE("без відкритої скрині її слоти недоступні") {
    server::Server server{worldWithChest()};
    Client client;
    enter(server, client);
    request(client, 1, 4, {IN_CHEST, 3}, {IN_INVENTORY, 10});
    server.tick();
    CHECK_FALSE(accepted(client.take()));

    open(server, client);
    closeWindow(client, 1);
    request(client, 1, 4, {IN_CHEST, 3}, {IN_INVENTORY, 10});
    server.tick();
    server.tick();
    CHECK(client.session->inventory().at(10).empty());
}

TEST_CASE("двоє бачать одну скриню") {
    server::Server server{worldWithChest()};
    Client first{"Перший"}, second{"Другий"};
    enter(server, first);
    enter(server, second);
    open(server, first);
    first.take();
    CHECK(lids(second.take()) == std::vector{1});  // кришку бачать і ті, хто поруч
    open(server, second);
    CHECK(lids(second.take()).empty());  // вона вже відкрита

    // обоє хапають той самий стак в один тік: дістається одному
    request(first, 1, 9, {IN_CHEST, 3}, {IN_INVENTORY, 0});
    request(second, 1, 9, {IN_CHEST, 3}, {IN_INVENTORY, 0});
    server.tick();
    const auto seen = second.take();
    CHECK(accepted(first.take()));
    CHECK_FALSE(accepted(seen));
    CHECK(first.session->inventory().at(0).count + second.session->inventory().at(0).count == 9);
    bool updated = false;
    for (const auto& packet : seen) {
        auto r = packet.reader();
        updated |= packet.id == PacketId::INVENTORY_SLOT && r.varuint() == 1 && r.varuint() == 3;
    }
    CHECK(updated);

    closeWindow(first, 1);
    server.tick();
    CHECK(lids(second.take()).empty());  // другий ще дивиться
    second.session->close();
    server.tick();
    server.tick();
    CHECK(lids(first.take()) == std::vector{0});  // вийшов із гри: кришка закрилась
}

TEST_CASE("стаки в одному вікні мають різні номери") {
    server::Server server{worldWithChest()};
    Client first{"Перший"}, second{"Другий"};
    for (auto* client : {&first, &second}) {
        enter(server, *client);
        auto player = client->session->player();
        player.inventory.put(0, STICK, 5);
        client->session->setPlayer(player);
        open(server, *client);
    }
    request(first, 1, 5, {IN_INVENTORY, 0}, {IN_CHEST, 0});
    request(second, 1, 2, {IN_INVENTORY, 0}, {IN_CHEST, 1});
    request(second, 1, 1, {IN_CHEST, 0}, {IN_INVENTORY, 5});
    server.tick();
    const auto& inventory = second.session->inventory();
    REQUIRE(inventory.at(5).count == 1);
    CHECK(inventory.at(0).stackId != inventory.at(5).stackId);
}

TEST_CASE("зламана скриня закриває вікно всім") {
    server::Server server{worldWithChest()};
    Client first{"Перший"}, second{"Другий"};
    enter(server, first);
    enter(server, second);
    open(server, first);
    request(first, 1, 2, {IN_CHEST, 3}, {ON_CURSOR, 0});
    server.tick();
    first.take();

    auto player = second.session->player();
    player.mode = game::GameMode::CREATIVE;
    second.session->setPlayer(player);
    second.breakBlock(X, Y, Z);
    server.tick();
    server.tick();
    bool closed = false;
    for (const auto& packet : first.take()) {
        if (packet.id == PacketId::CONTAINER_CLOSE) {
            auto r = packet.reader();
            CHECK(r.u8() == 1);
            CHECK(r.u8() == 0);
            closed = r.boolean();
        }
    }
    CHECK(closed);
    CHECK_FALSE(first.session->chest());
    CHECK(first.session->inventory().at(0).count == 2);  // з курсора повернулося

    request(first, 1, 7, {IN_CHEST, 3}, {IN_INVENTORY, 5});  // подвоїти речі не можна
    server.tick();
    CHECK_FALSE(accepted(first.take()));
}

TEST_CASE("запізніле закриття не чіпає нового вікна") {
    server::Server server{worldWithChest()};
    Client client;
    enter(server, client);
    open(server, client);
    closeWindow(client, 1);
    server.tick();
    open(server, client);
    closeWindow(client, 1);  // відповідь про перше вікно
    server.tick();
    CHECK(client.session->chest());
    closeWindow(client, 2);
    server.tick();
    CHECK_FALSE(client.session->chest());
}

TEST_CASE("далеко від скрині вікно закривається") {
    server::Server server{worldWithChest()};
    Client client;
    enter(server, client);
    open(server, client);
    client.session->setPosition({40.f, 16.f, 8.5f});
    server.tick();
    CHECK_FALSE(client.session->chest());
}

namespace {
    using game::chestAt;
    using world::BlockStorage;

    std::int32_t chestFacing(std::string_view direction) {
        return world::blockHash("minecraft:chest", {{"minecraft:cardinal_direction", direction}});
    }

    bool isLarge(const BlockStorage& blocks, core::BlockPos at) {
        const auto chest = chestAt(blocks, at);
        return chest && chest->right;
    }

    // поставити скриню так, як це робить Server
    void put(BlockStorage& blocks, core::BlockPos at, std::int32_t hash) {
        REQUIRE(blocks.setBlock(at.x, at.y, at.z, hash));
        game::joinChest(blocks, at);
    }

    // pairx, pairz з останніх даних скрині на цьому місці
    std::optional<std::pair<int, int>> shownPair(const std::vector<Received>& packets, core::BlockPos at) {
        std::optional<std::pair<int, int>> pair;
        for (const auto& packet : packets) {
            if (packet.id != PacketId::BLOCK_ACTOR_DATA) {
                continue;
            }
            auto r = packet.reader();
            const core::BlockPos where{static_cast<int>(r.varint()), static_cast<int>(r.varint()),
                                       static_cast<int>(r.varint())};
            if (where != at) {
                continue;
            }
            pair.reset();
            std::map<std::string, int> numbers;
            CHECK(r.u8() == 10);
            r.string();
            for (auto tag = r.u8(); tag != 0; tag = r.u8()) {
                const auto key = r.string();
                if (tag == 8) {
                    r.string();
                } else {
                    numbers[key] = static_cast<int>(r.varint());
                }
            }
            if (numbers.contains("pairx")) {
                pair = {numbers.at("pairx"), numbers.at("pairz")};
            }
        }
        return pair;
    }
}  // namespace

TEST_CASE("дві скрині поруч стають однією великою") {
    // хто дивиться на скриню спереду, бачить першу половину ліворуч
    struct Case {
        std::string_view facing;
        core::BlockPos left, right;
    };
    const auto check = [](const Case& c, bool leftFirst) {
        BlockStorage blocks{1};
        const auto hash = chestFacing(c.facing);
        put(blocks, leftFirst ? c.left : c.right, hash);
        CHECK_FALSE(isLarge(blocks, c.left));
        put(blocks, leftFirst ? c.right : c.left, hash);
        const game::Chest large{.left = c.left, .right = c.right};
        CHECK(chestAt(blocks, c.left) == large);
        CHECK(chestAt(blocks, c.right) == large);
    };
    for (const bool leftFirst : {true, false}) {
        check({"north", {6, 20, 5}, {5, 20, 5}}, leftFirst);
        check({"south", {5, 20, 5}, {6, 20, 5}}, leftFirst);
        check({"east", {5, 20, 6}, {5, 20, 5}}, leftFirst);
        check({"west", {5, 20, 5}, {5, 20, 6}}, leftFirst);
        check({"south", {-1, 20, 5}, {0, 20, 5}}, leftFirst);  // на межі чанків
    }
}

TEST_CASE("не всякі скрині зростаються") {
    BlockStorage blocks{1};
    const auto south = chestFacing("south");
    put(blocks, {1, 20, 1}, south);
    put(blocks, {1, 20, 2}, south);  // одна за одною
    CHECK_FALSE(isLarge(blocks, {1, 20, 2}));
    put(blocks, {1, 21, 1}, south);  // одна на одній
    CHECK_FALSE(isLarge(blocks, {1, 21, 1}));
    put(blocks, {2, 20, 1}, chestFacing("north"));  // дивиться в інший бік
    CHECK_FALSE(isLarge(blocks, {2, 20, 1}));

    put(blocks, {5, 20, 8}, south);
    put(blocks, {6, 20, 8}, south);
    put(blocks, {7, 20, 8}, south);  // третя зайва
    CHECK(isLarge(blocks, {5, 20, 8}));
    CHECK_FALSE(isLarge(blocks, {7, 20, 8}));
    put(blocks, {8, 20, 8}, south);  // а четверта їй пара
    CHECK(isLarge(blocks, {7, 20, 8}));
    CHECK(chestAt(blocks, {6, 20, 8}) == game::Chest{.left = {5, 20, 8}, .right = core::BlockPos{6, 20, 8}});

    game::splitChest(blocks, {5, 20, 8});
    CHECK_FALSE(isLarge(blocks, {5, 20, 8}));
    CHECK_FALSE(isLarge(blocks, {6, 20, 8}));
    CHECK_FALSE(chestAt(blocks, {0, 25, 0}));
}

TEST_CASE("пара великої скрині записується на диск") {
    world::Chunk chunk{world::airBlock()};
    world::Container container{std::vector<world::ItemStack>(27)};
    container.pairX = -1;
    chunk.setEntity(world::Chunk::cellAt(1, 2, 3), container);
    const auto again = world::unpackChunk(world::packChunk(chunk));
    const auto& read = std::get<world::Container>(*again.entity(1, 2, 3));
    CHECK(read.pairX == -1);
    CHECK(read.pairZ == 0);

    // версія 2: пари ще не було
    chunk.setEntity(world::Chunk::cellAt(1, 2, 3), world::Container{std::vector<world::ItemStack>(27)});
    auto old = world::packChunk(chunk);
    old[0] = 2;
    old.resize(old.size() - 2);
    CHECK(std::get<world::Container>(*world::unpackChunk(old).entity(1, 2, 3)).slots.size() == 27);
}

TEST_CASE("велика скриня на сервері: 54 слоти, потім знову дві звичайні") {
    server::Server server{worldWithChest()};
    Client client, watcher{"Глядач"};
    enter(server, client);
    enter(server, watcher);
    auto player = client.session->player();
    player.inventory.put(0, world::itemId("minecraft:chest"), 2);
    client.session->setPlayer(player);

    // сусідня відкрита комусь: вікно на 27 слотів застаріло, тож закривається
    open(server, watcher);
    CHECK(watcher.session->chest());
    client.move({8.5f, 16.f, 8.5f}, {}, 0.f, 180.f);  // дивиться на північ, скриня лицем на південь
    client.click(X + 1, Y - 1, Z, 1, 0);
    server.tick();
    server.tick();
    CHECK_FALSE(watcher.session->chest());
    const auto placed = client.take();
    CHECK(shownPair(placed, {X, Y, Z}) == std::pair{X + 1, Z});
    CHECK(shownPair(placed, {X + 1, Y, Z}) == std::pair{X, Z});

    // клік по правій половині показує всі 54 слоти, починаючи з лівої
    client.click(X + 1, Y, Z, 1, 5);
    server.tick();
    bool shown = false;
    int moved = 0;
    for (const auto& packet : client.take()) {
        auto r = packet.reader();
        if (packet.id == PacketId::INVENTORY_CONTENT && r.varuint() == 1) {
            CHECK(r.varuint() == 54);
            shown = true;
        }
        moved += packet.id == PacketId::BLOCK_EVENT ? 1 : 0;
    }
    CHECK(shown);
    CHECK(moved == 2);  // обидві кришки

    // другий відкриває через іншу половину, але бачить ту саму скриню
    watcher.click(X, Y, Z, 1, 5);
    server.tick();
    watcher.take();
    CHECK(watcher.session->chest() == client.session->chest());
    request(client, 1, 4, {IN_CHEST, 3}, {IN_CHEST, 53});  // з лівої в праву
    server.tick();
    CHECK(accepted(client.take()));
    CHECK(countOf(watcher.take(), PacketId::INVENTORY_SLOT) == 2);

    // ламаємо праву половину: випадає лише її вміст, ліва лишається зі своїм
    player = client.session->player();
    player.mode = game::GameMode::CREATIVE;
    client.session->setPlayer(player);
    client.breakBlock(X + 1, Y, Z);
    server.tick();
    server.tick();
    CHECK_FALSE(watcher.session->chest());
    const auto broken = client.take();
    CHECK(countOf(broken, PacketId::ADD_ITEM_ACTOR) == 1);
    CHECK_FALSE(shownPair(broken, {X, Y, Z}));

    watcher.click(X, Y, Z, 1, 5);
    server.tick();
    CHECK(watcher.session->chest() == game::Chest{.left = {X, Y, Z}, .right = {}});
    request(watcher, 1, 5, {IN_CHEST, 3}, {IN_INVENTORY, 7});
    server.tick();
    CHECK(accepted(watcher.take()));
}

TEST_CASE("навпочіпки скриня лишається окремою") {
    server::Server server{worldWithChest()};
    Client client;
    enter(server, client);
    auto player = client.session->player();
    player.inventory.put(0, world::itemId("minecraft:chest"), 1);
    client.session->setPlayer(player);
    client.move({8.5f, 16.f, 8.5f}, {}, 0.f, 180.f, true);
    client.click(X, Y, Z, 5, 0);
    server.tick();
    server.tick();
    const auto packets = client.take();
    CHECK(shownBlocks(packets).size() == 1);
    CHECK_FALSE(shownPair(packets, {X + 1, Y, Z}));
}
