#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <cstdlib>
#include <map>
#include <stdexcept>
#include <utility>

#include "Client.hpp"
#include "world/ChunkCodec.hpp"
#include "world/block/Blocks.hpp"
#include "world/gen/Generator.hpp"
#include "world/block/BlockRegistry.hpp"
#include "world/gen/Generator116.hpp"
#include "world/gen/Trees.hpp"

using namespace gc;

namespace {
    // рівна кам'яна плита далеко від початку координат
    class SlabGenerator : public world::Generator {
    public:
        world::Chunk generate(int, int) const override {
            world::Chunk chunk{world::airBlock()};
            for (int x = 0; x < 16; ++x) {
                for (int z = 0; z < 16; ++z) {
                    chunk.setBlock(x, 99, z, world::blocks::STONE.hash);
                }
            }
            return chunk;
        }
        int surfaceHeight(int, int) const override {
            return 99;
        }
        core::BlockPos spawn() const override {
            return {1000, 100, -500};
        }
    };
}  // namespace

TEST_CASE("генератор вибирається за назвою") {
    for (const auto name : world::generatorNames()) {
        const auto generator = world::makeGenerator(name, 5);
        CHECK(world::packChunk(generator->generate(3, -2)) == world::packChunk(generator->generate(3, -2)));
        CHECK(world::packChunk(generator->generate(3, -2)) != world::packChunk(world::makeGenerator(name, 6)->generate(3, -2)));
        const auto [x, y, z] = generator->spawn();
        CHECK(y > generator->surfaceHeight(x, z));
    }
    CHECK(std::ranges::contains(world::generatorNames(), "hills"));
    CHECK_THROWS_AS(world::makeGenerator("немає", 1), std::invalid_argument);
}

TEST_CASE("сервер бере світ і спавн зі свого генератора") {
    server::Server server{std::make_shared<storage::MemoryStore>(), std::make_shared<SlabGenerator>()};
    test::Client client;
    client.join(server);
    CHECK(client.session->spawn().x == 1000.f);
    CHECK(client.session->spawn().y == 100.f);
    CHECK(client.session->spawn().z == -500.f);
}

namespace {
    // сід і хеш карти біомів
    constexpr std::pair<std::uint64_t, std::uint32_t> BIOMES_OF_JAVA[]{
            {111, 0xe7aada31u},
            {1, 0x24f8b7a5u},
            {8675309, 0x6c56d94au},
    };
    struct NoiseOfJava {
        int x, y, z;
        double value;
    };
    constexpr NoiseOfJava NOISE_OF_JAVA[]{
            {0, 0, 0, -0.30504033181},
            {12, 8, -7, 12.5443306539},
            {-500, 9, 340, 27.6339369078},
            {25000, 12, -31000, -22.5328341601},
            {-7, 31, 1000, -4.13694055332},
    };

    bool isTree(std::int32_t hash) {
        static const auto registry = world::vanillaBlocks();
        const auto* block = registry.find(hash);
        const auto name = block ? registry.get<world::BlockType>(*block)->name : std::string_view{};
        return name.ends_with("_log") || name.ends_with("_leaves");
    }

    // найвищий блок землі: не повітря, не вода й не дерево
    int groundAt(const world::Chunk& chunk, int x, int z) {
        int y = 319;
        while (y > -64 && (chunk.getBlock(x, y, z) == world::airBlock() ||
                           chunk.getBlock(x, y, z) == world::blocks::WATER.hash || isTree(chunk.getBlock(x, y, z)))) {
            --y;
        }
        return y;
    }
}  // namespace

TEST_CASE("116: світ повний від -64, без дірок унизу") {
    const world::Generator116 generator{111};
    for (const auto [cx, cz] : {std::pair{0, 0}, {-7, 12}, {300, -450}, {-2000, -2000}}) {
        const auto chunk = generator.generate(cx, cz);
        std::map<std::int32_t, int> deep;
        for (int x = 0; x < 16; ++x) {
            for (int z = 0; z < 16; ++z) {
                CHECK(chunk.getBlock(x, -64, z) == world::blocks::BEDROCK.hash);
                CHECK(chunk.getBlock(x, -59, z) != world::blocks::BEDROCK.hash);
                CHECK(chunk.getBlock(x, 256, z) == world::airBlock());
                for (int y = -64; y < 0; ++y) {
                    ++deep[chunk.getBlock(x, y, z)];
                }
            }
        }
        CHECK_FALSE(deep.contains(world::airBlock()));
        CHECK_FALSE(deep.contains(world::blocks::STONE.hash));
        CHECK_FALSE(deep.contains(world::blocks::IRON_ORE.hash));  // лише сланцеві руди
        CHECK(deep[world::blocks::DEEPSLATE.hash] > 14000);
        CHECK(deep[world::blocks::DEEPSLATE_IRON_ORE.hash] > 0);
    }
}

TEST_CASE("116: surfaceHeight збігається з чанком, а вода стоїть на рівні моря") {
    const world::Generator116 generator{111};
    int seas = 0;
    for (int i = 0; i < 60; ++i) {
        const int cx = i * 37 - 1000;
        const int cz = 700 - i * 53;
        const auto chunk = generator.generate(cx, cz);
        for (const auto [x, z] : {std::pair{0, 0}, {15, 15}, {6, 9}}) {
            const int ground = groundAt(chunk, x, z);
            CHECK(generator.surfaceHeight(cx * 16 + x, cz * 16 + z) == ground);
            if (ground < 62) {
                ++seas;
                CHECK(chunk.getBlock(x, 62, z) == world::blocks::WATER.hash);
            }
            CHECK(chunk.getBlock(x, 63, z) != world::blocks::WATER.hash);
        }
    }
    CHECK(seas > 10);
}

TEST_CASE("116: між чанками немає стін") {
    const world::Generator116 generator{111};
    long inside = 0, border = 0;
    for (int cx = -20; cx < 20; ++cx) {
        const auto left = generator.generate(cx, 3);
        const auto right = generator.generate(cx + 1, 3);
        for (int z = 0; z < 16; ++z) {
            inside += std::abs(groundAt(left, 7, z) - groundAt(left, 8, z));
            border += std::abs(groundAt(left, 15, z) - groundAt(right, 0, z));
        }
    }
    CHECK(border < inside * 2 + 40);
}

TEST_CASE("116: біоми й шум ті самі, що в Java 1.16") {
    // еталон порахований бібліотекою cubiomes
    for (const auto& [seed, expected] : BIOMES_OF_JAVA) {
        const auto map = world::BiomeMap116{seed}.load({-4000, 3000, 257, 257});
        std::uint32_t hash = 0x811c9dc5;
        for (int z = 0; z < 257; ++z) {
            for (int x = 0; x < 257; ++x) {
                hash = (hash ^ static_cast<std::uint32_t>(map.at(x, z))) * 0x01000193;
            }
        }
        CHECK(hash == expected);
    }
    const world::Generator116 generator{111};
    for (const auto& [x, y, z, expected] : NOISE_OF_JAVA) {
        CHECK(std::abs(generator.blendedNoise(x, y, z) - expected) < 1e-6);
    }
}

TEST_CASE("116: гравець з'являється на суші") {
    for (const std::uint32_t seed : {111u, 1u, 2u, 3u, 2024u}) {
        const world::Generator116 generator{seed};
        const auto [x, y, z] = generator.spawn();
        const auto chunk = generator.generate(x >> 4, z >> 4);
        CHECK(groundAt(chunk, x & 15, z & 15) == y - 1);
        CHECK(y > 62);
        CHECK(chunk.getBlock(x & 15, y, z & 15) == world::airBlock());
    }
}

TEST_CASE("дерево на межі чанків таке саме, як посередині") {
    using world::TreeKind;
    for (int kind = 0; kind <= static_cast<int>(TreeKind::DARK_OAK); ++kind) {
        for (std::uint64_t seed = 0; seed < 40; ++seed) {
            CAPTURE(kind, seed);
            const auto plant = [&](int x, int z) {
                world::Chunk chunk{world::airBlock()};
                world::JavaRandom random{seed};
                world::plantTree(chunk, static_cast<TreeKind>(kind), x, 70, z, random);
                return chunk;
            };
            const auto whole = plant(8, 8);
            // ті самі координати дерева, але межа проходить через нього
            const auto west = plant(16, 8), east = plant(0, 8);
            const auto north = plant(8, 16), south = plant(8, 0);
            int blocks = 0, different = 0;
            for (int y = 60; y < 120; ++y) {
                for (int a = 0; a < 16; ++a) {
                    for (int b = 0; b < 16; ++b) {
                        const auto alongX = whole.getBlock(a, y, b);
                        blocks += alongX != world::airBlock();
                        different += alongX != (a < 8 ? west.getBlock(a + 8, y, b) : east.getBlock(a - 8, y, b));
                        const auto alongZ = whole.getBlock(b, y, a);
                        different += alongZ != (a < 8 ? north.getBlock(b, y, a + 8) : south.getBlock(b, y, a - 8));
                    }
                }
            }
            CHECK(blocks > 10);
            CHECK(different == 0);
            // далі за TREE_REACH нічого не росте
            CHECK(world::packChunk(plant(-world::TREE_REACH - 1, 8)) == world::packChunk(world::Chunk{world::airBlock()}));
            CHECK(world::packChunk(plant(16 + world::TREE_REACH, 8)) == world::packChunk(world::Chunk{world::airBlock()}));
        }
    }
}

TEST_CASE("116: дерева стоять на землі, а їхнє листя не обрізане межею") {
    const world::Generator116 generator{111};
    int logs = 0, floating = 0, edge = 0, edgeCut = 0, inner = 0, innerCut = 0;
    for (int i = 0; i < 400; ++i) {
        const int cx = i % 20 * 9 - 90;
        const int cz = i / 20 * 9 - 90;
        const auto chunk = generator.generate(cx, cz);
        for (int x = 0; x < 16; ++x) {
            for (int z = 0; z < 16; ++z) {
                const int ground = groundAt(chunk, x, z);
                if (isTree(chunk.getBlock(x, ground + 1, z))) {
                    ++logs;
                    floating += chunk.getBlock(x, ground, z) == world::airBlock();
                }
            }
        }
        if (i % 4 != 0) {
            continue;
        }
        const auto next = generator.generate(cx + 1, cz);
        for (int y = 62; y < 120; ++y) {
            for (int z = 0; z < 16; ++z) {
                if (isTree(chunk.getBlock(15, y, z))) {
                    ++edge;
                    edgeCut += !isTree(next.getBlock(0, y, z));
                }
                if (isTree(chunk.getBlock(7, y, z))) {
                    ++inner;
                    innerCut += !isTree(chunk.getBlock(8, y, z));
                }
            }
        }
    }
    CHECK(logs > 500);
    CHECK(floating == 0);
    REQUIRE(edge > 300);
    const double atEdge = static_cast<double>(edgeCut) / edge;
    const double inside = static_cast<double>(innerCut) / inner;
    INFO("межа " << atEdge << ", усередині " << inside);
    CHECK(std::abs(atEdge - inside) < 0.12);
}
