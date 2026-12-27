#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <stdexcept>

#include "Client.hpp"
#include "world/ChunkCodec.hpp"
#include "world/block/Blocks.hpp"
#include "world/gen/Generator.hpp"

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
