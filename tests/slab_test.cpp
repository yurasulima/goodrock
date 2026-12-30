#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

#include "game/BlockBreak.hpp"
#include "game/BlockUse.hpp"
#include "game/World.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"
#include "world/item/Recipes.hpp"

using namespace gc;
using core::BlockPos;
using game::UseResult;

namespace {
    constexpr BlockPos CENTER{8, 16, 8};
    constexpr BlockPos FLOOR{8, 15, 8};
    constexpr int BOTTOM_FACE = 0;
    constexpr int TOP_FACE = 1;
    constexpr int EAST_FACE = 5;

    std::int32_t slab(std::string_view half, std::string_view name = "minecraft:oak_slab") {
        return world::blockHash(name, {{"minecraft:vertical_half", half}});
    }
    const std::int32_t DOUBLED = slab("bottom", "minecraft:oak_double_slab");

    struct Fixture {
        Fixture() {
            for (int x = 5; x <= 11; ++x) {
                for (int z = 5; z <= 11; ++z) {
                    put({x, 15, z}, world::blocks::STONE.hash);
                    for (int y = 16; y <= 19; ++y) {
                        put({x, y, z}, world::airBlock());
                    }
                }
            }
        }

        void put(BlockPos at, std::int32_t block) {
            REQUIRE(world.blocks().setBlock(at.x, at.y, at.z, block));
        }
        std::int32_t at(BlockPos pos) const {
            return world.blocks().getBlock(pos.x, pos.y, pos.z);
        }
        game::UseOutcome click(BlockPos at, int face, bool upperHalf = false,
                               std::string_view item = "minecraft:oak_slab") {
            return game::useBlock(world,
                                  {.at = at, .face = face, .upperHalf = upperHalf, .item = world::itemId(item)});
        }
        void stand(float y) {
            world.addPlayer({8.5f, y, 8.5f});
        }

        game::World world{1};
    };
}  // namespace

TEST_CASE("полублоки: у кожного є предмет, пара, рецепт і ванільні стани") {
    const auto types = world::vanillaBlocks();
    int kinds = 0;
    for (const auto& item : world::items().all()) {
        const auto* block = types.find(world::items().blockOf(item.id));
        const auto* parts = block ? types.get<world::Slab>(*block) : nullptr;
        if (!parts) {
            continue;
        }
        CAPTURE(item.name);
        ++kinds;
        CHECK(block->hash == slab("bottom", item.name));
        CHECK(types.find(slab("top", item.name)));

        std::string pair{item.name};
        // у мідних слово стоїть раніше: waxed_double_cut_copper_slab
        const auto copper = pair.rfind("cut_copper");
        pair.insert(copper != std::string::npos ? copper : pair.rfind("slab"), "double_");
        CHECK(parts->doubled == pair);
        const auto* doubled = types.find(parts->doubled);
        REQUIRE(doubled);
        CHECK(doubled->hash == slab("bottom", pair));
        CHECK(world::items().find(parts->doubled) == nullptr);

        const bool isSnow = types.get<world::Mineable>(*block)->tool == world::ToolKind::SHOVEL;
        const auto* tool = world::items().toolOf(world::itemId(isSnow ? "minecraft:iron_shovel" : "minecraft:iron_pickaxe"));
        CHECK(world::dropOf(types, *block, tool) == &item);
        CHECK(world::dropOf(types, *doubled, tool) == &item);
        CHECK(types.get<world::Loot>(*doubled)->count == 2);

        int recipes = 0;
        for (const auto& recipe : world::recipes().all()) {
            if (recipe.output == item.id) {
                ++recipes;
                CHECK(recipe.count == 6);
                CHECK(recipe.width == 3);
                CHECK(recipe.height == 1);
            }
        }
        CHECK(recipes == 1);
    }
    CHECK(kinds >= 14);  // нові види лише додаються
}

TEST_CASE("полублок: на підлозі внизу, під стелею вгорі, на стіні за місцем кліку") {
    const struct {
        BlockPos wall;
        int face;
        bool upperHalf;
        std::string_view half;
    } cases[]{
            {{8, 15, 8}, TOP_FACE, true, "bottom"},
            {{8, 17, 8}, BOTTOM_FACE, false, "top"},
            {{7, 16, 8}, EAST_FACE, false, "bottom"},
            {{7, 16, 8}, EAST_FACE, true, "top"},
    };
    for (const auto& [wall, face, upperHalf, half] : cases) {
        CAPTURE(face, upperHalf);
        Fixture f;
        f.put(wall, world::blocks::STONE.hash);
        CHECK(f.click(wall, face, upperHalf).result == UseResult::ITEM_SPENT);
        CHECK(f.at(CENTER) == slab(half));
    }
}

TEST_CASE("полублок: клік по його вільному боку робить цілий блок") {
    for (const auto& [half, face] : {std::pair{"bottom", TOP_FACE}, std::pair{"top", BOTTOM_FACE}}) {
        CAPTURE(half);
        Fixture f;
        f.put(CENTER, slab(half));
        CHECK(f.click(CENTER, face).result == UseResult::ITEM_SPENT);
        CHECK(f.at(CENTER) == DOUBLED);
        CHECK(f.at({8, 15, 8}) == world::blocks::STONE.hash);
        CHECK(f.at({8, 17, 8}) == world::airBlock());
    }
}

TEST_CASE("полублок: доповнює сусідню клітинку, якщо там бракує саме цієї половини") {
    Fixture f;
    const BlockPos wall{7, 16, 8};
    f.put(wall, world::blocks::STONE.hash);
    f.put(CENTER, slab("bottom"));
    CHECK(f.click(wall, EAST_FACE, false).result == UseResult::REFUSED);
    CHECK(f.at(CENTER) == slab("bottom"));
    CHECK(f.click(wall, EAST_FACE, true).result == UseResult::ITEM_SPENT);
    CHECK(f.at(CENTER) == DOUBLED);

    f.put(CENTER, slab("top"));
    CHECK(f.click(FLOOR, TOP_FACE).result == UseResult::ITEM_SPENT);
    CHECK(f.at(CENTER) == DOUBLED);
}

TEST_CASE("полублок: зайняту половину, інший вид і цілий блок не чіпає") {
    Fixture f;
    const BlockPos above{8, 17, 8};
    f.put(CENTER, slab("top"));
    CHECK(f.click(CENTER, TOP_FACE).result == UseResult::ITEM_SPENT);
    CHECK(f.at(CENTER) == slab("top"));
    CHECK(f.at(above) == slab("bottom"));

    f.put(above, world::airBlock());
    f.put(CENTER, slab("bottom", "minecraft:birch_slab"));
    CHECK(f.click(CENTER, TOP_FACE).result == UseResult::ITEM_SPENT);
    CHECK(f.at(CENTER) == slab("bottom", "minecraft:birch_slab"));
    CHECK(f.at(above) == slab("bottom"));

    f.put(above, world::airBlock());
    f.put(CENTER, DOUBLED);
    CHECK(f.click(CENTER, TOP_FACE).result == UseResult::ITEM_SPENT);
    CHECK(f.at(CENTER) == DOUBLED);
    CHECK(f.at(above) == slab("bottom"));
}

TEST_CASE("полублок: гравець заважає лише тій половині, у якій стоїть") {
    SECTION("стоїть на нижньому: доповнити не можна") {
        Fixture f;
        f.put(CENTER, slab("bottom"));
        f.stand(16.5f);
        const auto outcome = f.click(CENTER, TOP_FACE);
        CHECK(outcome.result == UseResult::REFUSED);
        REQUIRE(outcome.restore.size() == 1);
        CHECK(outcome.restore[0] == CENTER);
        CHECK(f.at(CENTER) == slab("bottom"));
    }
    SECTION("підстрибнув на пів блока: нижній стає під ноги") {
        Fixture f;
        f.stand(16.5f);
        CHECK(f.click(FLOOR, TOP_FACE).result == UseResult::ITEM_SPENT);
    }
    SECTION("стоїть на підлозі: у ноги не можна") {
        Fixture f;
        f.stand(16.f);
        CHECK(f.click(FLOOR, TOP_FACE).result == UseResult::REFUSED);
    }
    SECTION("над головою верхній влазить, нижній ні") {
        Fixture f;
        const BlockPos wall{7, 18, 8};
        f.put(wall, world::blocks::STONE.hash);
        f.stand(16.5f);  // голова на 18.3
        CHECK(f.click(wall, EAST_FACE, false).result == UseResult::REFUSED);
        CHECK(f.click(wall, EAST_FACE, true).result == UseResult::ITEM_SPENT);
    }
}

TEST_CASE("полублок: у повітря не ставиться") {
    Fixture f;
    CHECK(f.click({8, 17, 8}, TOP_FACE).result == UseResult::REFUSED);
    CHECK(f.at({8, 18, 8}) == world::airBlock());
}

TEST_CASE("полублок: у воді мокрий, а цілий витісняє воду") {
    Fixture f;
    f.put(CENTER, world::blocks::WATER.hash);
    CHECK(f.click(FLOOR, TOP_FACE).result == UseResult::ITEM_SPENT);
    CHECK(f.at(CENTER) == slab("bottom"));
    CHECK(f.world.blocks().getLiquid(CENTER.x, CENTER.y, CENTER.z) == world::blocks::WATER.hash);

    CHECK(f.click(CENTER, TOP_FACE).result == UseResult::ITEM_SPENT);
    CHECK(f.at(CENTER) == DOUBLED);
    CHECK(f.world.blocks().getLiquid(CENTER.x, CENTER.y, CENTER.z) == world::airBlock());
}
