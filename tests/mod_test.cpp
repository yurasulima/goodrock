#include <catch2/catch_test_macros.hpp>
#include <goodrock/Mod.hpp>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include "Client.hpp"
#include "mod/LoadedMod.hpp"
#include "mod/ModRegistry.hpp"
#include "world/block/Blocks.hpp"
#include "world/gen/Generator.hpp"

using namespace gc;
using namespace gc::test;

namespace {
    // віддає тесту сервер, який отримав мод
    class SpyMod final : public goodrock::Mod {
    public:
        explicit SpyMod(goodrock::Server*& server) : server_{server} {}

        void onEnable(goodrock::Server& server) override {
            server_ = &server;
        }

    private:
        goodrock::Server*& server_;
    };

    class BrokenMod final : public goodrock::Mod {
    public:
        void onEnable(goodrock::Server& server) override {
            server.addCommand("command", [](goodrock::Player&, std::string_view) {});
            throw std::runtime_error("зламаний");
        }
    };

    // плита на висоті 50; усе, що за межами чанка, ядро має пропустити
    class SlabGenerator final : public goodrock::Generator {
    public:
        explicit SlabGenerator(goodrock::BlockId block) : block_{block} {}

        void generate(goodrock::Chunk& chunk, int chunkX, int) const override {
            if (chunkX == 7) {
                throw std::runtime_error("не вмію");
            }
            for (int x = -1; x <= 16; ++x) {
                for (int z = -1; z <= 16; ++z) {
                    chunk.fill(x, z, -1000, -64, block_);
                    chunk.setBlock(x, 50, z, block_);
                }
            }
        }
        int surfaceHeight(int, int) const override {
            return 50;
        }
        goodrock::Position spawn() const override {
            return {3, 51, 4};
        }

    private:
        goodrock::BlockId block_;
    };

    class SlabMod final : public goodrock::Mod {
    public:
        void onLoad(goodrock::Registry& registry) override {
            const auto glass = registry.block("minecraft:glass");
            registry.addGenerator("slab", [glass](std::uint32_t) { return std::make_unique<SlabGenerator>(glass); });
        }
    };

    class UnknownBlockMod final : public goodrock::Mod {
    public:
        void onLoad(goodrock::Registry& registry) override {
            registry.block("minecraft:nothing");
        }
    };

    std::vector<mod::LoadedMod> listOf(mod::LoadedMod mod) {
        std::vector<mod::LoadedMod> mods;
        mods.push_back(std::move(mod));
        return mods;
    }

    mod::LoadedMod loaded(goodrock::Mod* mod) {
        return {.name = "test", .library = nullptr, .mod = {mod, [](goodrock::Mod* old) { delete old; }}};
    }
}  // namespace

TEST_CASE("моди: без папки сервер просто працює без модів") {
    CHECK(mod::loadMods("такої папки немає").empty());
}

TEST_CASE("моди: можуть читати й міняти світ, і гравець це бачить") {
    server::Server server;
    goodrock::Server* api = nullptr;
    server.addMod(loaded(new SpyMod{api}));
    REQUIRE(api);
    Client player;
    player.join(server);
    player.move({8.5f, 16.f, 8.5f});
    server.tick();
    player.take();

    CHECK(api->setBlock({9, 20, 9}, "minecraft:glass"));
    CHECK(api->blockAt({9, 20, 9}) == "minecraft:glass");
    api->broadcast("скло!");
    server.tick();
    const auto packets = player.take();
    CHECK(shownBlocks(packets).size() == 1);
    REQUIRE(shownTexts(packets).size() == 1);
    CHECK(shownTexts(packets)[0].message == "скло!");

    CHECK_FALSE(api->setBlock({9, 20, 9}, "minecraft:nothing"));
    CHECK_FALSE(api->setBlock({100000, 20, 9}, "minecraft:glass"));
}

TEST_CASE("моди: мод, що не ввімкнувся, не заважає серверу") {
    server::Server server;
    server.addMod(loaded(new BrokenMod));
    server.tick();
    SUCCEED();
}

TEST_CASE("моди: генератор із мода створює світ") {
    world::Generators generators;
    CHECK(mod::registerMods(listOf(loaded(new SlabMod)), generators).size() == 1);
    const auto generator = generators.make("slab", 1);

    const auto chunk = generator->generate(0, 0);
    CHECK(chunk.getBlock(0, 50, 15) == world::blocks::GLASS.hash);
    CHECK(chunk.getBlock(0, -64, 0) == world::blocks::GLASS.hash);
    CHECK(chunk.getBlock(0, 51, 0) == world::airBlock());
    CHECK(generator->generate(7, 0).getBlock(0, 50, 0) == world::airBlock());  // виняток: порожній чанк

    server::Server server{std::make_shared<storage::MemoryStore>(), generator};
    Client player;
    player.join(server);
    CHECK(player.session->spawn().y == 51.f);
}

TEST_CASE("моди: мод із помилкою в onLoad і зайнята назва генератора") {
    world::Generators generators;
    CHECK(mod::registerMods(listOf(loaded(new UnknownBlockMod)), generators).empty());
    CHECK(mod::registerMods(listOf(loaded(new SlabMod)), generators).size() == 1);
    CHECK(mod::registerMods(listOf(loaded(new SlabMod)), generators).empty());
}
