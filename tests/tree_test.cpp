#include <catch2/catch_test_macros.hpp>
#include <map>
#include <tuple>
#include <vector>

#include "world/gen/HillsGenerator.hpp"
#include "world/gen/Trees.hpp"
#include "world/block/Blocks.hpp"

using namespace gc;
using namespace gc::world;

namespace {
    Tree oak(int x, int z, int height = 5) {
        return {.x = x, .y = 20, .z = z, .height = height, .log = blocks::OAK_LOG.hash, .leaves = blocks::OAK_LEAVES.hash};
    }

    bool isLog(std::int32_t block) {
        return block == blocks::OAK_LOG.hash || block == blocks::BIRCH_LOG.hash;
    }
    bool isLeaf(std::int32_t block) {
        return block == blocks::OAK_LEAVES.hash || block == blocks::BIRCH_LEAVES.hash;
    }

    // шматок світу, складений із чанків
    struct Land {
        HillsGenerator hills;
        std::map<std::pair<int, int>, Chunk> chunks;

        std::int32_t at(int x, int y, int z) {
            const std::pair key{x >> 4, z >> 4};
            auto it = chunks.find(key);
            if (it == chunks.end()) {
                it = chunks.emplace(key, hills.generate(key.first, key.second)).first;
            }
            return it->second.getBlock(x & 15, y, z & 15);
        }
    };
}  // namespace

TEST_CASE("дерево на межі чотирьох чанків ціле, у якому б порядку їх не малювали") {
    const auto tree = oak(0, 0);
    std::size_t drawn = 0;
    for (int cx = -1; cx <= 0; ++cx) {
        for (int cz = -1; cz <= 0; ++cz) {
            Chunk chunk{airBlock()};
            placeTree(chunk, cx, cz, tree);
            for (int x = 0; x < 16; ++x) {
                for (int z = 0; z < 16; ++z) {
                    for (int y = 20; y < 30; ++y) {
                        drawn += chunk.getBlock(x, y, z) != airBlock() ? 1 : 0;
                    }
                }
            }
        }
    }
    std::map<std::tuple<int, int, int>, std::int32_t> expected;
    for (const auto& [at, block] : treeBlocks(tree)) {
        expected[{at.x, at.y, at.z}] = block;
    }
    CHECK(drawn == expected.size());
    CHECK(expected.at({0, 20, 0}) == blocks::OAK_LOG.hash);
    CHECK(expected.at({0, 24, 0}) == blocks::OAK_LOG.hash);
    CHECK(expected.at({0, 25, 0}) == blocks::OAK_LEAVES.hash);
    CHECK_FALSE(expected.contains({1, 25, 1}));  // верхівка хрестиком
}

TEST_CASE("листя не псує землю й сусідні стовбури") {
    Chunk chunk{airBlock()};
    chunk.setBlock(9, 23, 8, blocks::STONE.hash);
    placeTree(chunk, 0, 0, oak(8, 8));
    placeTree(chunk, 0, 0, oak(11, 8));
    CHECK(chunk.getBlock(9, 23, 8) == blocks::STONE.hash);
    for (int y = 20; y < 25; ++y) {
        CHECK(chunk.getBlock(8, y, 8) == blocks::OAK_LOG.hash);
        CHECK(chunk.getBlock(11, y, 8) == blocks::OAK_LOG.hash);
    }
    CHECK(chunk.getBlock(8, 19, 8) == blocks::DIRT.hash);
}

TEST_CASE("дерева у світі: на землі, цілі, десь ліс, а десь поле") {
    Land land;
    int trees = 0, empty = 0, dense = 0;
    for (int cx = -10; cx < 10; ++cx) {
        for (int cz = -10; cz < 10; ++cz) {
            int here = 0;
            for (int x = cx * 16; x < cx * 16 + 16; ++x) {
                for (int z = cz * 16; z < cz * 16 + 16; ++z) {
                    const int y = land.hills.surfaceHeight(x, z) + 1;
                    if (!isLog(land.at(x, y, z))) {
                        continue;
                    }
                    ++here;
                    CHECK(land.at(x, y - 1, z) == blocks::DIRT.hash);
                    int top = y;
                    while (isLog(land.at(x, top, z))) {
                        ++top;
                    }
                    CHECK(top - y >= 4);
                    CHECK(top - y <= 7);
                    CHECK(isLeaf(land.at(x, top, z)));
                    // широкий шар крони доходить на два блоки в кожен бік, зокрема через межу чанка
                    for (const auto& [dx, dz] : {std::pair{2, 0}, {-2, 0}, {0, 2}, {0, -2}}) {
                        CHECK(land.at(x + dx, top - 2, z + dz) != airBlock());
                    }
                }
            }
            trees += here;
            empty += here == 0 ? 1 : 0;
            dense += here >= 5 ? 1 : 0;
        }
    }
    CAPTURE(trees, empty, dense);
    CHECK(trees > 200);
    CHECK(empty > 100);
    CHECK(dense > 15);
    for (int x = -3; x < 20; ++x) {  // галявина на спавні
        for (int z = -3; z < 20; ++z) {
            CHECK_FALSE(isLog(land.at(x, 16, z)));
        }
    }
}
