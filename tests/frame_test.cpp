#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "Client.hpp"
#include "game/BlockBreak.hpp"
#include "game/Frames.hpp"
#include "server/ChunkEncoder.hpp"
#include "storage/MemoryStore.hpp"
#include "world/ChunkCodec.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"

using namespace gc;
using namespace gc::test;

namespace {
    constexpr std::int64_t MAP = 0x4000000000000123;
    const auto FRAME = world::itemId("minecraft:frame");
    const auto FILLED = world::itemId("minecraft:filled_map");
    const auto STICK = world::itemId("minecraft:stick");
    // стіна посеред повітря, рамка висить на її південній грані
    constexpr core::BlockPos WALL{10, 18, 8};
    constexpr core::BlockPos AT{10, 18, 9};
    constexpr int SOUTH = 3;

    std::int32_t frameBlock(int facing, bool withMap = false) {
        return world::blockHash(
                "minecraft:frame",
                {{"facing_direction", facing}, {"item_frame_map_bit", withMap}, {"item_frame_photo_bit", false}});
    }

    const world::ItemFrame& frameAt(const world::BlockStorage& blocks, core::BlockPos at = AT) {
        return std::get<world::ItemFrame>(*blocks.entity(at.x, at.y, at.z));
    }

    // світ із рамкою, у якій уже щось є
    std::shared_ptr<storage::MemoryStore> worldWithFrame(const world::ItemStack& inside = {}) {
        const auto store = std::make_shared<storage::MemoryStore>();
        auto chunk = world::ChunkSource{}.load(0, 0);
        chunk.setBlock(WALL.x, WALL.y, WALL.z, world::blocks::STONE.hash);
        chunk.setBlock(AT.x, AT.y, AT.z, frameBlock(SOUTH, inside.map != 0));
        chunk.setEntity(world::Chunk::cellAt(AT.x, AT.y, AT.z), world::ItemFrame{.slots = {inside}});
        store->put({{world::chunkKey(0, 0), world::packChunk(chunk)}});
        return store;
    }

    void enter(server::Server& server, Client& client, game::GameMode mode = game::GameMode::SURVIVAL) {
        client.join(server);
        auto player = client.session->savedPlayer();
        player.mode = mode;
        player.inventory = {};
        player.inventory.put(0, FILLED, 1, 0, MAP);
        player.inventory.put(1, STICK, 5);
        client.session->setPlayer(player);
        client.move({8.5f, 16.f, 10.5f});
        server.tick();
        client.take();
    }

    struct ShownFrame {
        std::string item;  // порожньо: рамка порожня
        std::int64_t map = 0;
        float degrees = 0.f;

        bool operator==(const ShownFrame&) const = default;
    };

    // читає NBT так, як це робить клієнт
    ShownFrame readFrame(BinaryReader& r) {
        ShownFrame frame;
        CHECK(r.u8() == 10);
        r.string();
        int depth = 1;
        while (depth > 0) {
            const int type = r.u8();
            if (type == 0) {
                --depth;
                continue;
            }
            const auto key = r.string();
            switch (type) {
                case 1:
                    r.u8();
                    break;
                case 2:
                    r.le<std::uint16_t>();
                    break;
                case 3:
                    r.varint();
                    break;
                case 4:
                    frame.map = r.varint();
                    break;
                case 5: {
                    const float value = r.f32();
                    if (key == "ItemRotation") {
                        frame.degrees = value;
                    }
                    break;
                }
                case 8: {
                    const auto text = r.string();
                    if (key == "Name") {
                        frame.item = text;
                    } else if (key == "id") {
                        CHECK(text == "ItemFrame");
                    }
                    break;
                }
                case 10:
                    ++depth;
                    break;
                default:
                    FAIL("незнайомий тег " << type);
            }
        }
        CHECK(r.remaining() == 0);
        return frame;
    }

    std::vector<ShownFrame> shownFrames(const std::vector<Received>& packets) {
        std::vector<ShownFrame> result;
        for (const auto& packet : packets) {
            if (packet.id == PacketId::BLOCK_ACTOR_DATA) {
                auto r = packet.reader();
                CHECK(r.varint() == AT.x);
                CHECK(r.varint() == AT.y);
                CHECK(r.varint() == AT.z);
                result.push_back(readFrame(r));
            }
        }
        return result;
    }

    void click(server::Server& server, Client& client, int slot, bool repeated = false) {
        client.click(AT.x, AT.y, AT.z, SOUTH, slot, 0.f, repeated);
        server.tick();
    }

    void hit(server::Server& server, Client& client) {
        client.move({8.5f, 16.f, 10.5f}, {{BlockAction::START, AT.x, AT.y, AT.z, SOUTH}});
        server.tick();
    }

    game::BlockUse placing(core::BlockPos on, int face) {
        return {.at = on, .face = face, .item = FRAME};
    }

    // що випало у світ
    std::vector<entity::DroppedItem> dropped(game::World& world) {
        std::vector<entity::DroppedItem> items;
        for (const auto& command : world.commands().take()) {
            if (const auto* spawn = std::get_if<game::SpawnItem>(&command)) {
                items.push_back(spawn->item);
            }
        }
        return items;
    }
}  // namespace

TEST_CASE("рамка: вішається на будь-яку грань стіни, але не на повітря й траву") {
    game::World world{1};
    auto& blocks = world.blocks();
    REQUIRE(blocks.setBlock(5, 100, 5, world::blocks::STONE.hash));
    for (int face = 0; face < 6; ++face) {
        INFO(face);
        CHECK(game::useBlock(world, placing({5, 100, 5}, face)).result == game::UseResult::ITEM_SPENT);
    }
    CHECK(blocks.getBlock(5, 99, 5) == frameBlock(0));
    CHECK(blocks.getBlock(5, 101, 5) == frameBlock(1));
    CHECK(blocks.getBlock(5, 100, 4) == frameBlock(2));
    CHECK(blocks.getBlock(5, 100, 6) == frameBlock(3));
    CHECK(blocks.getBlock(4, 100, 5) == frameBlock(4));
    CHECK(blocks.getBlock(6, 100, 5) == frameBlock(5));
    CHECK_FALSE(blocks.isSolid(5, 101, 5));
    CHECK(game::framesOn(blocks, {5, 100, 5}).size() == 6);

    REQUIRE(blocks.setBlock(9, 100, 5, world::blocks::SHORT_GRASS.hash));
    CHECK(game::useBlock(world, placing({9, 100, 5}, 1)).result == game::UseResult::REFUSED);
    CHECK(game::useBlock(world, placing({9, 110, 5}, 1)).result == game::UseResult::REFUSED);
}

TEST_CASE("рамка: падає разом із предметом, коли зникає її стіна") {
    game::World world{1};
    auto& blocks = world.blocks();
    REQUIRE(blocks.setBlock(5, 100, 5, world::blocks::STONE.hash));
    REQUIRE(blocks.setBlock(5, 100, 7, world::blocks::STONE.hash));
    REQUIRE(game::useBlock(world, placing({5, 100, 5}, 3)).result == game::UseResult::ITEM_SPENT);  // між двома стінами
    REQUIRE(game::useBlock(world, {.at = {5, 100, 6}, .face = 3, .item = FILLED, .map = MAP}).result ==
            game::UseResult::ITEM_SPENT);

    REQUIRE(game::removeBlock(world, {5, 100, 7}));  // не та стіна, на якій вона висить
    CHECK(blocks.getBlock(5, 100, 6) == frameBlock(3, true));
    CHECK(dropped(world).empty());

    REQUIRE(game::removeBlock(world, {5, 100, 5}));
    CHECK(blocks.getBlock(5, 100, 6) == world::airBlock());
    CHECK_FALSE(blocks.entity(5, 100, 6));
    const auto items = dropped(world);
    REQUIRE(items.size() == 2);
    CHECK(items[0].id == FILLED);
    CHECK(items[0].map == MAP);
    CHECK(items[1].id == FRAME);
}

TEST_CASE("рамка: бере мапу з руки, розтягується на весь блок і крутить її по 90 градусів") {
    server::Server server{worldWithFrame()};
    Client client;
    enter(server, client);
    click(server, client, 0);
    auto packets = client.take();
    CHECK(shownFrames(packets) == std::vector<ShownFrame>{{"minecraft:filled_map", MAP, 0.f}});
    CHECK(shownBlocks(packets) == std::vector<ShownBlock>{{AT.x, AT.y, AT.z, frameBlock(SOUTH, true)}});
    CHECK(client.session->player().inventory().at(0).empty());

    click(server, client, 0, true);  // кнопку ще тримають: крутити не можна
    CHECK(shownFrames(client.take()).empty());
    for (const float degrees : {90.f, 180.f, 270.f, 0.f}) {
        click(server, client, 0);
        CHECK(shownFrames(client.take()) == std::vector<ShownFrame>{{"minecraft:filled_map", MAP, degrees}});
    }
}

TEST_CASE("рамка: бере один предмет зі стака й крутить його по 45 градусів, а у творчості руку не чіпає") {
    server::Server server{worldWithFrame()};
    Client client;
    enter(server, client);
    SECTION("виживання") {
        click(server, client, 1);
        CHECK(client.session->player().inventory().at(1).count == 4);
        client.take();
        click(server, client, 1);
        const auto packets = client.take();
        CHECK(shownFrames(packets) == std::vector<ShownFrame>{{"minecraft:stick", 0, 45.f}});
        CHECK(shownBlocks(packets) == std::vector<ShownBlock>{{AT.x, AT.y, AT.z, frameBlock(SOUTH)}});
        CHECK(client.session->player().inventory().at(1).count == 4);
    }
    SECTION("творчість") {
        auto player = client.session->savedPlayer();
        player.mode = game::GameMode::CREATIVE;
        client.session->setPlayer(player);
        click(server, client, 1);
        CHECK(client.session->player().inventory().at(1).count == 5);
        CHECK(shownFrames(client.take()) == std::vector<ShownFrame>{{"minecraft:stick", 0, 0.f}});
    }
}

TEST_CASE("рамка: пердить від кожного кліку, навіть порожня") {
    server::Server server{worldWithFrame()};
    Client client, neighbour;
    enter(server, client);
    enter(server, neighbour);
    client.take();
    for (const int slot : {5, 1, 1}) {  // порожня рука, вставити, повернути
        click(server, client, slot);
        for (auto* listener : {&client, &neighbour}) {
            const auto packets = listener->take();
            REQUIRE(countOf(packets, PacketId::PLAY_SOUND) == 1);
            const auto packet = *std::ranges::find(packets, PacketId::PLAY_SOUND, &Received::id);
            auto r = packet.reader();
            CHECK(r.string() == "random.burp");
            CHECK(r.varint() == AT.x * 8 + 4);
            CHECK(r.varint() == AT.y * 8 + 4);
            CHECK(r.varint() == AT.z * 8 + 4);
            CHECK(r.f32() == 1.f);
            const float pitch = r.f32();
            CHECK(pitch >= 0.4f);
            CHECK(pitch <= 0.65f);
            CHECK(r.varint() == 0);
            CHECK(r.remaining() == 5);
        }
    }
}

TEST_CASE("рамка: перший удар вибиває предмет, другий ламає її саму") {
    server::Server server{worldWithFrame({.id = FILLED, .count = 1, .map = MAP})};
    Client client;
    SECTION("виживання: мапа випадає") {
        enter(server, client);
        hit(server, client);
        const auto packets = client.take();
        CHECK(shownFrames(packets) == std::vector<ShownFrame>{{}});
        CHECK(shownBlocks(packets) == std::vector<ShownBlock>{{AT.x, AT.y, AT.z, frameBlock(SOUTH)}});
        CHECK(has(packets, PacketId::ADD_ITEM_ACTOR));

        hit(server, client);
        for (int i = 0; i < 8; ++i) {
            server.tick();
        }
        client.move({8.5f, 16.f, 10.5f}, {{BlockAction::DESTROY, AT.x, AT.y, AT.z, SOUTH}});
        server.tick();
        CHECK(shownBlocks(client.take()) == std::vector<ShownBlock>{{AT.x, AT.y, AT.z, world::airBlock()}});
    }
    SECTION("творчість: нічого не випадає") {
        enter(server, client, game::GameMode::CREATIVE);
        client.breakBlock(AT.x, AT.y, AT.z);
        hit(server, client);  // обидва пакети в тому ж тіку це один удар
        auto packets = client.take();
        CHECK(shownFrames(packets).back() == ShownFrame{});
        CHECK(shownBlocks(packets).back() == ShownBlock{AT.x, AT.y, AT.z, frameBlock(SOUTH)});
        CHECK_FALSE(has(packets, PacketId::ADD_ITEM_ACTOR));

        client.breakBlock(AT.x, AT.y, AT.z);
        server.tick();
        CHECK(shownBlocks(client.take()).back() == ShownBlock{AT.x, AT.y, AT.z, world::airBlock()});
    }
}

TEST_CASE("рамка: відмова повертає клієнту і предмет у ній") {
    server::Server server{worldWithFrame({.id = FILLED, .count = 1, .map = MAP})};
    Client client;
    enter(server, client);
    client.move({8.5f, 16.f, 10.5f}, {{BlockAction::DESTROY, AT.x, AT.y, AT.z, SOUTH}});  // ламати й не починав
    server.tick();
    CHECK(shownFrames(client.take()) == std::vector<ShownFrame>{{"minecraft:filled_map", MAP, 0.f}});
}

TEST_CASE("рамка: предмет і поворот зберігаються у світі") {
    const world::ItemStack map{.id = FILLED, .count = 1, .map = MAP};
    const auto store = worldWithFrame(map);
    {
        server::Server server{store};
        Client client;
        enter(server, client);
        click(server, client, 5);
        server.stop();
    }
    const auto chunk = world::ChunkSource{store}.load(0, 0);
    const auto& frame = std::get<world::ItemFrame>(*chunk.entity(AT.x, AT.y, AT.z));
    CHECK(frame.slots[0].id == FILLED);
    CHECK(frame.slots[0].map == MAP);
    CHECK(frame.turns == 2);

    // новий гравець отримує рамку вже в самому чанку: вона там єдина блок-сутність, тож стоїть у кінці
    const auto bytes = server::encodeChunk(chunk);
    core::BinaryWriter expected;
    protocol::writeBlockEntity(expected, "ItemFrame", AT.x, AT.y, AT.z, {},
                               protocol::FramedItem{.name = "minecraft:filled_map", .map = MAP, .degrees = 90.f});
    REQUIRE(bytes.size() > expected.data().size());
    CHECK(std::equal(expected.data().rbegin(), expected.data().rend(), bytes.rbegin()));
}

TEST_CASE("рамка: навпочіпки з блоком у руці ставимо його поруч, а не в рамку") {
    game::World world{1};
    auto& blocks = world.blocks();
    REQUIRE(blocks.setBlock(5, 100, 5, world::blocks::STONE.hash));
    REQUIRE(game::useBlock(world, placing({5, 100, 5}, 1)).result == game::UseResult::ITEM_SPENT);
    const auto stone = world::itemId("minecraft:stone");
    CHECK(game::useBlock(world, {.at = {5, 101, 5}, .face = 1, .item = stone, .sneaking = true}).result ==
          game::UseResult::ITEM_SPENT);
    CHECK(blocks.getBlock(5, 102, 5) == world::blocks::STONE.hash);
    CHECK(frameAt(blocks, {5, 101, 5}).slots[0].empty());
}
