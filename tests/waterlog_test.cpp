#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <memory>
#include <string_view>
#include <vector>

#include "BareHills.hpp"
#include "Client.hpp"
#include "game/BlockBreak.hpp"
#include "game/BlockUse.hpp"
#include "game/World.hpp"
#include "server/ChunkEncoder.hpp"
#include "storage/MemoryStore.hpp"
#include "world/ChunkCodec.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"

using namespace gc;
using core::BlockPos;
using world::airBlock;
using world::blocks::STONE;
using world::blocks::WATER;

namespace {
    constexpr int TOP = 1;
    constexpr BlockPos FLOOR{8, 15, 8};
    constexpr BlockPos AT{8, 16, 8};

    // басейн глибиною один блок
    struct Pool {
        Pool() {
            for (int x = 5; x <= 11; ++x) {
                for (int z = 5; z <= 11; ++z) {
                    world.blocks().setBlock(x, 15, z, STONE.hash);
                    world.blocks().setBlock(x, 16, z, WATER.hash);
                    world.blocks().setBlock(x, 17, z, airBlock());
                    world.blocks().setBlock(x, 18, z, airBlock());
                }
            }
            world.blocks().takeChanges();
        }

        void place(std::string_view item) {
            const auto result = game::useBlock(world, {.at = FLOOR, .face = TOP, .item = world::itemId(item)});
            REQUIRE(result.result == game::UseResult::ITEM_SPENT);
        }
        std::int32_t block(int dy = 0) const {
            return world.blocks().getBlock(AT.x, AT.y + dy, AT.z);
        }
        std::int32_t liquid(int dy = 0) const {
            return world.blocks().getLiquid(AT.x, AT.y + dy, AT.z);
        }

        game::World world{1};
    };
}  // namespace

TEST_CASE("скриня, люк і листя у воді не витісняють її, а після ламання вода на місці") {
    for (const auto* item : {"minecraft:chest", "minecraft:trapdoor", "minecraft:oak_leaves"}) {
        CAPTURE(item);
        Pool pool;
        pool.place(item);
        CHECK(pool.block() != WATER.hash);
        CHECK(pool.liquid() == WATER.hash);
        REQUIRE(game::removeBlock(pool.world, AT));
        CHECK(pool.block() == WATER.hash);
        CHECK(pool.liquid() == airBlock());
    }
}

TEST_CASE("камінь витісняє воду, і після ламання лишається повітря") {
    Pool pool;
    pool.place("minecraft:stone");
    CHECK(pool.liquid() == airBlock());
    REQUIRE(game::removeBlock(pool.world, AT));
    CHECK(pool.block() == airBlock());
}

TEST_CASE("у дверей мокра лише та половина, що у воді, і відкривання води не чіпає") {
    Pool pool;
    pool.place("minecraft:wooden_door");
    CHECK(pool.liquid(0) == WATER.hash);
    CHECK(pool.liquid(1) == airBlock());

    const auto closed = pool.block();
    game::useBlock(pool.world, {.at = AT, .face = 2});
    CHECK(pool.block() != closed);
    CHECK(pool.liquid(0) == WATER.hash);

    // ламаємо верхню, зникають обидві
    REQUIRE(game::removeBlock(pool.world, {AT.x, AT.y + 1, AT.z}));
    CHECK(pool.block(0) == WATER.hash);
    CHECK(pool.block(1) == airBlock());
}

TEST_CASE("журнал розповідає про другий шар, лише коли він змінився") {
    Pool pool;
    auto& blocks = pool.world.blocks();
    pool.place("minecraft:oak_leaves");
    const auto placed = blocks.takeChanges();
    REQUIRE(placed.size() == 2);
    CHECK(placed[0].layer == 0);
    CHECK(placed[1].layer == 1);
    CHECK(placed[1].block == WATER.hash);

    blocks.setBlock(AT.x, AT.y, AT.z, WATER.hash);  // листя прибрали, вода знову сама є блоком
    const auto removed = blocks.takeChanges();
    REQUIRE(removed.size() == 2);
    CHECK(removed[1].block == airBlock());

    blocks.setBlock(AT.x, AT.y, AT.z, airBlock());  // саму воду прибрати можна
    CHECK(blocks.takeChanges().size() == 1);
    CHECK(pool.block() == airBlock());
}

TEST_CASE("вода другого шару переживає запис і читання") {
    world::Chunk chunk{airBlock()};
    chunk.setLiquid(3, -64, 7, WATER.hash);
    chunk.setLiquid(15, 319, 0, WATER.hash);
    const auto copy = world::unpackChunk(world::packChunk(chunk));
    CHECK(copy.liquids().size() == 2);
    CHECK(copy.getLiquid(3, -64, 7) == WATER.hash);
    CHECK(copy.getLiquid(15, 319, 0) == WATER.hash);
    CHECK(copy.getLiquid(3, -63, 7) == airBlock());

    auto broken = world::packChunk(chunk);
    broken.pop_back();
    CHECK_THROWS(world::unpackChunk(broken));
}

TEST_CASE("чанк версії 3 читається, як і раніше") {
    world::Chunk chunk{airBlock()};
    chunk.setBlock(1, 20, 2, STONE.hash);
    auto old = world::packChunk(chunk);
    old[0] = 3;
    REQUIRE(old.back() == 0);  // у версії 4 тут кількість кубів із водою
    old.pop_back();
    const auto copy = world::unpackChunk(old);
    CHECK(copy.getBlock(1, 20, 2) == STONE.hash);
    CHECK(copy.liquids().empty());
}

TEST_CASE("клієнт отримує два шари лише для куба з водою") {
    world::Chunk chunk{airBlock()};
    chunk.setLiquid(0, -64, 0, WATER.hash);
    const auto payload = server::encodeChunk(chunk);
    core::BinaryReader r{payload};
    CHECK(r.u8() == 9);
    CHECK(r.u8() == 2);
    CHECK(static_cast<std::int8_t>(r.u8()) == -4);
    CHECK(r.u8() == 1);  // блоки: саме повітря
    CHECK(r.varint() == airBlock());
    CHECK(r.u8() == (1 << 1 | 1));  // вода: два види, один біт на клітинку
    CHECK(r.le<std::uint32_t>() == 1u);
    r.bytes(127 * 4);
    CHECK(r.varint() == 2);
    CHECK(r.varint() == airBlock());
    CHECK(r.varint() == WATER.hash);
    CHECK(r.u8() == 9);  // наступний куб сухий
    CHECK(r.u8() == 1);
    CHECK(static_cast<std::int8_t>(r.u8()) == -3);
}

TEST_CASE("відмова повертає клієнту обидва шари") {
    const auto store = std::make_shared<storage::MemoryStore>();
    server::Server server{store, std::make_shared<test::BareHills>()};
    test::Client player{"Перший", "1"};
    player.join(server);
    player.move({8.5f, 16.f, 8.5f});
    server.tick();
    player.take();

    player.breakBlock(60, 15, 8);  // задалеко
    server.tick();
    const auto packets = player.take();
    CHECK(test::shownBlocks(packets).size() == 1);
    const std::vector<test::ShownBlock> dry{{60, 15, 8, airBlock()}};
    CHECK(test::shownBlocks(packets, 1) == dry);
}
