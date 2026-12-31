#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <memory>

#include "BareHills.hpp"
#include "Client.hpp"
#include "StarterKit.hpp"
#include "game/PlayerData.hpp"
#include "storage/MemoryStore.hpp"
#include "world/block/Blocks.hpp"

using namespace gc;
using namespace gc::test;

// Android у творчості ламає лише через PlayerAuthInput, окремого PlayerAction може й не бути
TEST_CASE("творчість: на місце зламаного блока можна поставити інший") {
    constexpr protocol::Vec3 GROUND{8.5f, 16.f, 8.5f};
    auto data = playerWithBlocks();
    data.mode = game::GameMode::CREATIVE;
    auto store = std::make_shared<storage::MemoryStore>();
    store->put({{game::playerKey("1"), game::packPlayer(data)}});
    server::Server server{store, std::make_shared<BareHills>()};
    Client player{"Перший", "1"};
    player.join(server);
    player.move(GROUND);
    server.tick();
    player.take();

    player.move(GROUND, {{.action = BlockAction::START, .x = 10, .y = 15, .z = 8, .face = 1},
                         {.action = BlockAction::DESTROY, .x = 10, .y = 15, .z = 8, .face = 1}});
    server.tick();
    CHECK(shownBlocks(player.take()) == std::vector<ShownBlock>{{10, 15, 8, world::airBlock()}});

    player.click(10, 14, 8, 1, 0);  // на дно ямки
    server.tick();
    const auto shown = shownBlocks(player.take());
    REQUIRE(shown.size() == 1);
    CHECK(shown[0].y == 15);
    CHECK(shown[0].block == world::items().blockOf(data.inventory.at(0).id));
}
