#include <catch2/catch_test_macros.hpp>
#include <map>
#include <set>
#include <tuple>

#include "world/gen/OreGenerator.hpp"
#include "world/gen/HillsGenerator.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"
#include "world/item/Recipes.hpp"

using namespace gc::world;

namespace {
    constexpr Ore ORES[]{
            {.block = blocks::COAL_ORE,
             .deepBlock = blocks::DEEPSLATE_COAL_ORE,
             .veins = 24,
             .size = 17,
             .minY = 1,
             .maxY = 64},
            {.block = blocks::IRON_ORE,
             .deepBlock = blocks::DEEPSLATE_IRON_ORE,
             .veins = 16,
             .size = 9,
             .minY = 1,
             .maxY = 48},
    };

    Chunk stoneChunk() {
        return Chunk{blocks::STONE.hash};
    }

    std::map<std::int32_t, int> countBlocks(const Chunk& chunk) {
        std::map<std::int32_t, int> count;
        for (int y = -64; y < 320; ++y) {
            for (int x = 0; x < 16; ++x) {
                for (int z = 0; z < 16; ++z) {
                    ++count[chunk.getBlock(x, y, z)];
                }
            }
        }
        return count;
    }
}  // namespace

TEST_CASE("руди є, і їх розумна кількість") {
    int coal = 0, iron = 0;
    for (int cx = 0; cx < 10; ++cx) {
        auto chunk = stoneChunk();
        placeOres(chunk, cx, 3, 111, ORES);
        const auto count = countBlocks(chunk);
        CHECK(count.size() == 3);
        coal += count.at(blocks::COAL_ORE.hash);
        iron += count.at(blocks::IRON_ORE.hash);
    }
    INFO("вугілля на чанк " << coal / 10 << ", заліза " << iron / 10);
    CHECK(coal > 1500);
    CHECK(coal < 6000);
    CHECK(iron > 400);
    CHECK(iron < 2000);
    CHECK(coal > iron);
}

TEST_CASE("руди заміняють лише камінь і не залежать від порядку") {
    auto dirt = Chunk{blocks::DIRT.hash};
    placeOres(dirt, 0, 0, 111, ORES);
    CHECK(countBlocks(dirt).size() == 1);

    auto first = stoneChunk(), again = stoneChunk(), other = stoneChunk();
    placeOres(first, -5, 7, 111, ORES);
    placeOres(again, -5, 7, 111, ORES);
    placeOres(other, -5, 7, 112, ORES);
    bool same = true, differs = false;
    for (int y = 0; y < 70; ++y) {
        for (int x = 0; x < 16; ++x) {
            for (int z = 0; z < 16; ++z) {
                same &= first.getBlock(x, y, z) == again.getBlock(x, y, z);
                differs |= first.getBlock(x, y, z) != other.getBlock(x, y, z);
            }
        }
    }
    CHECK(same);
    CHECK(differs);  // інший сід, інші жили
}

TEST_CASE("жила на межі чанків не обривається") {
    // руда по один бік межі має продовжуватися по інший так само часто, як усередині чанка
    int borderOre = 0, borderPairs = 0, innerOre = 0, innerPairs = 0;
    for (int cz = -10; cz < 10; ++cz) {
        for (int cx = -2; cx < 2; ++cx) {  // зокрема межа між -1 і 0
            auto left = stoneChunk(), right = stoneChunk();
            placeOres(left, cx, cz, 111, ORES);
            placeOres(right, cx + 1, cz, 111, ORES);
            for (int y = 0; y < 70; ++y) {
                for (int z = 0; z < 16; ++z) {
                    if (const auto block = left.getBlock(15, y, z); block != blocks::STONE.hash) {
                        ++borderOre;
                        borderPairs += right.getBlock(0, y, z) == block;
                    }
                    if (const auto block = left.getBlock(7, y, z); block != blocks::STONE.hash) {
                        ++innerOre;
                        innerPairs += left.getBlock(8, y, z) == block;
                    }
                }
            }
        }
    }
    REQUIRE(borderOre > 500);
    const double border = static_cast<double>(borderPairs) / borderOre;
    const double inner = static_cast<double>(innerPairs) / innerOre;
    INFO("межа " << border << ", усередині " << inner);
    CHECK(border > inner - 0.08);
    CHECK(border < inner + 0.08);
}

TEST_CASE("руда є і біля спавну, а бедрок і трава цілі") {
    int coal = 0, iron = 0;
    for (int cx = -2; cx <= 2; ++cx) {
        for (int cz = -2; cz <= 2; ++cz) {
            const auto chunk = HillsGenerator{}.generate(cx, cz);
            const auto count = countBlocks(chunk);
            CHECK(count.at(blocks::BEDROCK.hash) == 256);
            coal += count.contains(blocks::COAL_ORE.hash) ? count.at(blocks::COAL_ORE.hash) : 0;
            iron += count.contains(blocks::IRON_ORE.hash) ? count.at(blocks::IRON_ORE.hash) : 0;
        }
    }
    INFO("на 25 чанків: вугілля " << coal << ", заліза " << iron);
    CHECK(coal > 500);
    CHECK(iron > 200);
}

TEST_CASE("залізну руду бере лише кам'яна кирка або краща") {
    const auto registry = vanillaBlocks();
    const auto harvests = [&](std::string_view block, std::string_view tool) {
        const auto* mineable = registry.get<Mineable>(*registry.find(block));
        return canHarvest(*mineable, items().toolOf(items().find(tool)->id));
    };
    CHECK(harvests("minecraft:coal_ore", "minecraft:wooden_pickaxe"));
    CHECK_FALSE(harvests("minecraft:iron_ore", "minecraft:wooden_pickaxe"));
    CHECK(harvests("minecraft:iron_ore", "minecraft:stone_pickaxe"));
    CHECK_FALSE(harvests("minecraft:iron_ore", "minecraft:iron_axe"));
    CHECK(registry.get<Loot>(*registry.find("minecraft:iron_ore"))->item == "minecraft:raw_iron");
}

TEST_CASE("залізні інструменти мають рецепти") {
    std::set<std::int16_t> made;
    for (const auto& recipe : recipes().all()) {
        made.insert(recipe.output);
    }
    for (const auto name : {"minecraft:iron_pickaxe", "minecraft:iron_axe", "minecraft:iron_shovel",
                            "minecraft:iron_sword", "minecraft:iron_block"}) {
        CHECK(made.contains(items().find(name)->id));
    }
}
