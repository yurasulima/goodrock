#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <memory>
#include <string_view>

#include "game/BlockBreak.hpp"
#include "game/BlockUse.hpp"
#include "game/FallDamage.hpp"
#include "game/World.hpp"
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
    constexpr int DRY = -1;
    constexpr int FALLING = 8;
    constexpr int FLOOR = 100;  // високо над землею, щоб рельєф не заважав

    // кам'яний майданчик від -16 до 31 у повітрі; вода стоїть на рівні Y
    struct Field {
        static constexpr int Y = FLOOR + 1;

        Field() {
            for (int x = -16; x < 32; ++x) {
                for (int z = -16; z < 32; ++z) {
                    put({x, FLOOR, z}, STONE.hash);
                }
            }
            run(20);
        }

        void put(BlockPos at, std::int32_t block) {
            REQUIRE(world.blocks().setBlock(at.x, at.y, at.z, block));
        }
        void run(int ticks) {
            for (int i = 0; i < ticks; ++i) {
                world.tick(0.05f);
            }
        }
        // чекаємо, доки вода заспокоїться
        void settle() {
            for (int i = 0; i < 2000; ++i) {
                world.tick(0.05f);
                if (world.water().awake() == 0) {
                    return;
                }
            }
            FAIL("вода ніяк не заспокоїться");
        }
        int level(BlockPos at) const {
            const auto& types = world.blocks().types();
            const auto* block = types.find(world.blocks().getBlock(at.x, at.y, at.z));
            return block && types.has<world::Liquid>(*block) ? block->index : DRY;
        }
        int wet() const {
            int total = 0;
            for (int x = -16; x < 32; ++x) {
                for (int z = -16; z < 32; ++z) {
                    total += level({x, Y, z}) != DRY;
                }
            }
            return total;
        }

        game::World world{2};
    };
}  // namespace

TEST_CASE("вода розтікається ромбом на сім блоків, а без джерела висихає") {
    Field f;
    f.put({8, Field::Y, 8}, WATER.hash);
    f.run(4);
    CHECK(f.wet() == 1);  // перший крок лише через п'ять тіків
    f.settle();
    for (int x = -16; x < 32; ++x) {
        for (int z = -16; z < 32; ++z) {
            CAPTURE(x, z);
            const int distance = std::abs(x - 8) + std::abs(z - 8);
            CHECK(f.level({x, Field::Y, z}) == (distance <= 7 ? distance : DRY));
        }
    }

    f.put({8, Field::Y, 8}, airBlock());
    f.settle();
    CHECK(f.wet() == 0);
}

TEST_CASE("джерело це water, а течія flowing_water, і стару течію сервер виправляє") {
    Field f;
    const auto& types = f.world.blocks().types();
    f.put({8, Field::Y, 8}, WATER.hash);
    f.settle();
    CHECK(f.world.blocks().getBlock(8, Field::Y, 8) == WATER.hash);
    const auto flowing = f.world.blocks().getBlock(9, Field::Y, 8);
    CHECK(types.find(flowing)->type == types.find("minecraft:flowing_water")->type);

    // так течія зберігалася спочатку
    f.put({9, Field::Y, 8}, types.with(*types.find(WATER.hash), {{.key = "liquid_depth", .value = 1}}));
    f.settle();
    CHECK(f.world.blocks().getBlock(9, Field::Y, 8) == flowing);
}

TEST_CASE("спокійна вода нічого не коштує й нічого не міняє") {
    Field f;
    f.put({8, Field::Y, 8}, WATER.hash);
    f.settle();
    f.world.blocks().takeChanges();
    f.run(50);
    CHECK(f.world.water().awake() == 0);
    CHECK(f.world.blocks().takeChanges().empty());
}

TEST_CASE("вода тече лише до найближчої ями й падає в неї") {
    Field f;
    f.put({12, FLOOR, 8}, airBlock());  // чотири блоки на схід
    f.put({8, Field::Y, 8}, WATER.hash);
    f.settle();
    CHECK(f.level({9, Field::Y, 8}) == 1);
    CHECK(f.level({12, Field::Y, 8}) == 4);
    CHECK(f.level({12, FLOOR, 8}) == FALLING);
    CHECK(f.level({12, FLOOR - 1, 8}) == FALLING);
    CHECK(f.level({7, Field::Y, 8}) == DRY);
    CHECK(f.level({8, Field::Y, 9}) == DRY);
    CHECK(f.level({13, Field::Y, 8}) == DRY);  // за яму не перетікає
}

TEST_CASE("дві ями на однаковій відстані отримують воду обидві") {
    Field f;
    f.put({10, FLOOR, 8}, airBlock());
    f.put({8, FLOOR, 6}, airBlock());
    f.put({8, FLOOR, 12}, airBlock());  // ця далі
    f.put({8, Field::Y, 8}, WATER.hash);
    f.settle();
    CHECK(f.level({10, FLOOR, 8}) == FALLING);
    CHECK(f.level({8, FLOOR, 6}) == FALLING);
    CHECK(f.level({8, FLOOR, 12}) == DRY);
}

TEST_CASE("водоспад унизу розтікається знову на сім блоків") {
    Field f;
    f.put({8, Field::Y + 5, 8}, WATER.hash);
    f.settle();
    CHECK(f.level({8, Field::Y + 1, 8}) == FALLING);
    CHECK(f.level({8, Field::Y, 8}) == FALLING);
    // джерело в повітрі розтікається ще й на блок убік, тому падають п'ять стовпів
    CHECK(f.level({9, Field::Y, 8}) == FALLING);
    CHECK(f.level({10, Field::Y, 8}) == 1);
    CHECK(f.level({16, Field::Y, 8}) == 7);
    CHECK(f.level({17, Field::Y, 8}) == DRY);
}

TEST_CASE("криниця 2x2 нескінченна, а одне джерело ні") {
    Field f;
    for (int x = 7; x <= 10; ++x) {
        for (int z = 7; z <= 10; ++z) {
            if (x == 7 || x == 10 || z == 7 || z == 10) {
                f.put({x, Field::Y, z}, STONE.hash);
            }
        }
    }
    f.put({8, Field::Y, 8}, WATER.hash);
    f.put({9, Field::Y, 9}, WATER.hash);
    f.settle();
    CHECK(f.level({8, Field::Y, 9}) == 0);
    CHECK(f.level({9, Field::Y, 8}) == 0);
    f.put({8, Field::Y, 8}, airBlock());  // зачерпнули відром
    f.settle();
    CHECK(f.level({8, Field::Y, 8}) == 0);
}

TEST_CASE("стіна спиняє воду, а зламана пускає далі") {
    Field f;
    for (int z = -16; z < 32; ++z) {
        f.put({10, Field::Y, z}, STONE.hash);
    }
    f.put({8, Field::Y, 8}, WATER.hash);
    f.settle();
    CHECK(f.level({11, Field::Y, 8}) == DRY);
    REQUIRE(game::removeBlock(f.world, {10, Field::Y, 8}));
    f.settle();
    CHECK(f.level({10, Field::Y, 8}) == 2);
    CHECK(f.level({11, Field::Y, 8}) == 3);
}

TEST_CASE("вода змиває траву й обходить двері") {
    Field f;
    const auto& types = f.world.blocks().types();
    f.put({9, Field::Y, 8}, types.find("minecraft:short_grass")->hash);
    const auto door = types.find("minecraft:wooden_door")->hash;
    f.put({7, Field::Y, 8}, door);
    f.world.events().clear();
    f.put({8, Field::Y, 8}, WATER.hash);
    f.settle();
    CHECK(f.level({9, Field::Y, 8}) == 1);
    CHECK(f.world.events().size() == 1);
    CHECK(f.world.blocks().getBlock(7, Field::Y, 8) == door);
    CHECK(f.world.blocks().getLiquid(7, Field::Y, 8) == airBlock());
}

TEST_CASE("мокра скриня сама є джерелом") {
    Field f;
    f.put({8, Field::Y, 8}, WATER.hash);
    REQUIRE(game::useBlock(f.world, {.at = {8, FLOOR, 8}, .face = 1, .item = world::itemId("minecraft:chest")}).result ==
            game::UseResult::ITEM_SPENT);
    REQUIRE(f.world.blocks().getLiquid(8, Field::Y, 8) == WATER.hash);
    f.settle();
    CHECK(f.level({9, Field::Y, 8}) == 1);
    CHECK(f.level({15, Field::Y, 8}) == 7);
}

TEST_CASE("велика повінь ділиться на тіки й усе одно доходить до кінця") {
    Field f;
    for (int x = -16; x < 32; x += 2) {
        for (int z = -16; z < 32; z += 2) {
            f.put({x, Field::Y, z}, WATER.hash);
        }
    }
    std::size_t most = 0;
    for (int i = 0; i < 400; ++i) {
        f.world.blocks().takeChanges();
        f.world.tick(0.05f);
        most = std::max(most, f.world.blocks().takeChanges().size());
    }
    f.settle();
    CHECK(most <= game::Water::PER_TICK * 5);
    for (int x = 0; x < 16; ++x) {  // на краях вода йде в прірву, тому дивимось середину
        for (int z = 0; z < 16; ++z) {
            CHECK(f.level({x, Field::Y, z}) != DRY);
        }
    }
}

TEST_CASE("течія, яку застало збереження, дотікає після перезапуску") {
    const auto store = std::make_shared<storage::MemoryStore>();
    {
        Field f;
        f.put({8, Field::Y, 8}, WATER.hash);
        f.run(12);  // встигла пройти лише кілька блоків
        REQUIRE(f.level({15, Field::Y, 8}) == DRY);
        REQUIRE(f.level({9, Field::Y, 8}) == 1);
        for (const auto& [cx, cz, chunk] : f.world.blocks().beginSave()) {
            store->put({{world::chunkKey(cx, cz), world::packChunk(chunk)}});
        }
    }
    game::World again{2, world::ChunkSource{store}};
    for (int i = 0; i < 100; ++i) {
        again.tick(0.05f);
    }
    const auto& types = again.blocks().types();
    const auto* far = types.find(again.blocks().getBlock(15, Field::Y, 8));
    REQUIRE(far != nullptr);
    CHECK(types.has<world::Liquid>(*far));
    CHECK(again.water().awake() == 0);
}

TEST_CASE("течія теж рятує від падіння") {
    Field f;
    f.put({8, Field::Y, 8}, WATER.hash);
    f.settle();
    CHECK(game::isInWater(f.world.blocks(), {10.5f, Field::Y + 0.f, 8.5f}));
    CHECK_FALSE(game::isInWater(f.world.blocks(), {20.5f, Field::Y + 0.f, 8.5f}));
}
