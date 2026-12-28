#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <vector>

#include "Client.hpp"
#include "StarterKit.hpp"
#include "storage/MemoryStore.hpp"
#include "world/gen/HillsGenerator.hpp"
#include "world/block/BlockRegistry.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"

using namespace gc;
using namespace gc::test;
using world::blocks::GRASS;
using world::blocks::SHORT_GRASS;

namespace {
    // рівна галявина, вся в траві
    class Meadow : public world::Generator {
    public:
        world::Chunk generate(int, int) const override {
            world::Chunk chunk{world::airBlock()};
            for (int x = 0; x < 16; ++x) {
                for (int z = 0; z < 16; ++z) {
                    chunk.setBlock(x, 14, z, world::blocks::DIRT.hash);
                    chunk.setBlock(x, 15, z, GRASS.hash);
                    chunk.setBlock(x, 16, z, SHORT_GRASS.hash);
                }
            }
            return chunk;
        }
        int surfaceHeight(int, int) const override {
            return 15;
        }
        core::BlockPos spawn() const override {
            return {8, 16, 8};
        }
    };

    constexpr protocol::Vec3 GROUND{8.5f, 16.f, 8.5f};

    struct Fixture {
        Fixture() {
            auto data = playerWithBlocks();
            data.mode = game::GameMode::SURVIVAL;
            data.inventory.put(1, world::itemId("minecraft:wooden_door"), 1);
            store->put({{game::playerKey("1"), game::packPlayer(data)}});
            server = std::make_unique<server::Server>(store, std::make_shared<Meadow>());
            player.join(*server);
            player.move(GROUND);
            server->tick();
            player.take();
        }
        std::vector<Received> tick(int count = 1) {
            for (int i = 0; i < count; ++i) {
                server->tick();
            }
            return player.take();
        }
        std::vector<ShownBlock> dig(int x, int y, int z, int ticks) {
            player.move(GROUND, {{.action = BlockAction::START, .x = x, .y = y, .z = z, .face = 1}});
            tick(ticks);
            player.move(GROUND, {{.action = BlockAction::DESTROY, .x = x, .y = y, .z = z, .face = 1}});
            return shownBlocks(tick());
        }

        std::shared_ptr<storage::MemoryStore> store = std::make_shared<storage::MemoryStore>();
        std::unique_ptr<server::Server> server;
        Client player{"Перший", "1"};
    };
}  // namespace

TEST_CASE("трава росте лише на дерні, острівцями") {
    const world::HillsGenerator hills;
    int lawn = 0, tufts = 0, fewest = 256, most = 0;
    for (int cx = -8; cx < 8; ++cx) {
        for (int cz = -8; cz < 8; ++cz) {
            const auto chunk = hills.generate(cx, cz);
            int here = 0, ground = 0;
            for (int x = 0; x < 16; ++x) {
                for (int z = 0; z < 16; ++z) {
                    const int top = hills.surfaceHeight(cx * 16 + x, cz * 16 + z);
                    const bool tuft = chunk.getBlock(x, top + 1, z) == SHORT_GRASS.hash;
                    const bool onLawn = chunk.getBlock(x, top, z) == GRASS.hash;
                    REQUIRE((onLawn || !tuft));
                    here += tuft ? 1 : 0;
                    ground += onLawn ? 1 : 0;
                }
            }
            lawn += ground;
            tufts += here;
            if (ground == 256) {
                fewest = std::min(fewest, here);
                most = std::max(most, here);
            }
        }
    }
    CAPTURE(lawn, tufts, fewest, most);
    CHECK(tufts > lawn / 10);
    CHECK(tufts < lawn / 4);
    CHECK(most > fewest * 4);
}

TEST_CASE("блок стає на місце трави, а не поруч") {
    Fixture f;
    f.player.click(10, 16, 8, 1, 0);  // клац по самій траві
    CHECK(shownBlocks(f.tick()) == std::vector<ShownBlock>{{10, 16, 8, world::blocks::STONE.hash}});
    CHECK(f.player.session->player().inventory().at(0).empty());

    f.player.click(11, 15, 8, 1, 2);  // і по землі під травою
    CHECK(shownBlocks(f.tick()) == std::vector<ShownBlock>{{11, 16, 8, world::blocks::DIRT.hash}});

    f.player.click(9, 16, 10, 4, 1);  // двері теж, навіть якщо влучили збоку
    const auto door = shownBlocks(f.tick());
    CHECK(std::ranges::count(door, 9, &ShownBlock::x) == 2);
    CHECK(f.player.session->player().inventory().at(1).empty());

    f.player.click(8, 16, 8, 1, 3);  // у траву, де стоїть сам гравець, не можна
    CHECK(shownBlocks(f.tick()) == std::vector<ShownBlock>{{8, 16, 8, SHORT_GRASS.hash}});
}

TEST_CASE("трава зникає разом із землею під нею") {
    Fixture f;
    const auto shown = f.dig(10, 15, 8, 20);
    CHECK(shown.size() == 2);
    CHECK(std::ranges::count(shown, ShownBlock{10, 15, 8, world::airBlock()}) == 1);
    CHECK(std::ranges::count(shown, ShownBlock{10, 16, 8, world::airBlock()}) == 1);
}

TEST_CASE("із трави насіння випадає приблизно раз на вісім") {
    Fixture f;
    int tufts = 0;
    int seeds = 0;
    for (int x = 4; x <= 12; ++x) {
        for (int z = 4; z <= 12; ++z) {
            REQUIRE(f.dig(x, 16, z, 0) == std::vector<ShownBlock>{{x, 16, z, world::airBlock()}});
            ++tufts;
        }
    }
    // збираємо все, що лежить довкола
    for (int x = 4; x <= 12; x += 2) {
        for (int z = 4; z <= 12; ++z) {
            f.player.move({static_cast<float>(x) + 0.5f, 16.f, static_cast<float>(z) + 0.5f});
            f.tick(5);
        }
    }
    for (int slot = 0; slot < 36; ++slot) {
        const auto& stack = f.player.session->player().inventory().at(slot);
        seeds += stack.id == world::itemId("minecraft:wheat_seeds") ? stack.count : 0;
    }
    CHECK(tufts == 81);
    CHECK(seeds > 0);  // у середньому десять
    CHECK(seeds < 30);
    const auto types = world::vanillaBlocks();
    CHECK(types.get<world::Loot>(*types.find("minecraft:short_grass"))->chance == 0.125f);
}
