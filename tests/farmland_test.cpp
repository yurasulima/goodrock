#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <random>

#include "game/Farming.hpp"
#include "game/World.hpp"
#include "world/BlockStorage.hpp"
#include "world/ChunkCodec.hpp"
#include "world/block/Blocks.hpp"

using namespace gc;

namespace {
    constexpr core::BlockPos AT{8, 100, 8};  // високо в повітрі: води з рельєфу поруч немає

    std::int32_t farmland(int moisture) {
        return world::blockHash("minecraft:farmland", {{"moisturized_amount", moisture}});
    }

    struct Field {
        world::BlockStorage blocks{1};

        explicit Field(int moisture) {
            REQUIRE(blocks.setBlock(AT.x, AT.y, AT.z, farmland(moisture)));
        }
        void water(int dx, int dy, int dz) {
            REQUIRE(blocks.setBlock(AT.x + dx, AT.y + dy, AT.z + dz, world::blocks::WATER.hash));
        }
        std::int32_t tick() {
            game::tickFarmland(blocks, AT);
            return blocks.getBlock(AT.x, AT.y, AT.z);
        }
    };
}  // namespace

TEST_CASE("грядка без води сохне по одному й стає землею") {
    Field field{7};
    for (int moisture = 6; moisture >= 0; --moisture) {
        CHECK(field.tick() == farmland(moisture));
    }
    CHECK(field.tick() == world::blocks::DIRT.hash);
    CHECK(field.tick() == world::blocks::DIRT.hash);  // землі цей тік уже не стосується
}

TEST_CASE("грядка бачить воду за чотири блоки й на блок вище") {
    struct Place {
        int dx, dy, dz;
        bool wet;
    };
    const Place places[]{{4, 0, 0, true},   {-4, 0, 4, true}, {4, 1, -4, true}, {5, 0, 0, false},
                         {0, 0, -5, false}, {1, 2, 0, false}, {1, -1, 0, false}};
    for (const auto& [dx, dy, dz, wet] : places) {
        CAPTURE(dx, dy, dz);
        Field field{3};
        field.water(dx, dy, dz);
        CHECK(field.tick() == farmland(wet ? 7 : 2));
    }
}

TEST_CASE("мокра грядка біля води світ не змінює") {
    Field field{7};
    field.water(1, 0, 0);
    field.blocks.takeChanges();
    CHECK(field.tick() == farmland(7));
    CHECK(field.blocks.takeChanges().empty());
}

TEST_CASE("випадковий тік вибирає лише грядки, тричі за 4096 тіків") {
    std::mt19937 random{1};
    world::BlockStorage blocks{1};
    CHECK(blocks.pickRandomTicks(random).empty());

    REQUIRE(blocks.setBlock(-3, 100, 5, farmland(0)));
    int picked = 0;
    for (int i = 0; i < 4096 * 100; ++i) {
        for (const auto at : blocks.pickRandomTicks(random)) {
            CHECK(at == core::BlockPos{-3, 100, 5});
            ++picked;
        }
    }
    CHECK(picked > 240);
    CHECK(picked < 360);
}

TEST_CASE("грядка в завантаженому чанку теж тікає, а у вивантаженому ні") {
    std::mt19937 random{1};
    world::Chunk chunk{world::blocks::AIR.hash};
    for (int x = 0; x < 16; ++x) {
        for (int z = 0; z < 16; ++z) {
            for (int y = 96; y < 112; ++y) {
                chunk.setBlock(x, y, z, farmland(0));
            }
        }
    }
    world::BlockStorage blocks{0};
    blocks.insert(5, 5, chunk);
    CHECK(blocks.pickRandomTicks(random).size() == 3);  // куб самих грядок: влучають усі три спроби
    blocks.unload([](int, int) { return false; });
    CHECK(blocks.pickRandomTicks(random).empty());
}

TEST_CASE("світ сам сушить грядку") {
    game::World world{0};
    REQUIRE(world.blocks().setBlock(AT.x, AT.y, AT.z, farmland(0)));
    int ticks = 0;
    while (world.blocks().getBlock(AT.x, AT.y, AT.z) != world::blocks::DIRT.hash && ticks < 200'000) {
        world.tick(0.05f);
        ++ticks;
    }
    CHECK(ticks < 200'000);
}


namespace {
    // одна грядка в повітрі, на ній можна посіяти пшеницю
    struct Bed {
        game::World world{1};

        void restore(bool sown = false) {
            auto& blocks = world.blocks();
            blocks.setBlock(AT.x, AT.y, AT.z, farmland(7));
            blocks.setBlock(AT.x, AT.y + 1, AT.z,
                            sown ? world::blockHash("minecraft:wheat", {{"growth", 3}}) : world::airBlock());
        }
        bool land(float height, float x = 8.5f, float y = 101.f) {
            game::trampleFarmland(world, {.x = x, .y = y, .z = 8.5f}, height);
            return world.blocks().getBlock(AT.x, AT.y, AT.z) == world::blocks::DIRT.hash;
        }
        int trampled(float height) {
            int count = 0;
            for (int i = 0; i < 1000; ++i) {
                restore();
                count += land(height) ? 1 : 0;
            }
            return count;
        }
    };
}  // namespace

TEST_CASE("витоптування: що вище падіння, то певніше грядка стає землею") {
    Bed bed;
    CHECK(bed.trampled(0.f) == 0);  // просто йде
    CHECK(bed.trampled(0.5f) == 0);
    const int jumped = bed.trampled(1.25f);
    CHECK(jumped > 700);
    CHECK(jumped < 800);
    CHECK(bed.trampled(1.5f) == 1000);
    CHECK(bed.trampled(30.f) == 1000);
}

TEST_CASE("витоптування: пшениця випадає, а сусідня грядка ціла") {
    Bed bed;
    bed.restore(true);
    CHECK_FALSE(bed.land(5.f, 9.5f));  // приземлився поруч
    bed.world.commands().take();
    bed.world.events().clear();

    CHECK(bed.land(5.f, 8.5f, 100.9375f));  // клієнт вважає грядку трохи нижчою за блок
    CHECK(bed.world.blocks().getBlock(AT.x, AT.y + 1, AT.z) == world::airBlock());
    CHECK(bed.world.commands().take().size() == 1);  // молода: одна насінина
    CHECK(bed.world.events().size() == 1);
}
