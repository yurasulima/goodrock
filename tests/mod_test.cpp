#include <catch2/catch_test_macros.hpp>
#include <goodrock/Mod.hpp>
#include <stdexcept>
#include <vector>

#include "Client.hpp"
#include "mod/LoadedMod.hpp"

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
