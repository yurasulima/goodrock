#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <memory>
#include <random>
#include <string_view>
#include <vector>

#include "BareHills.hpp"
#include "Client.hpp"
#include "game/Farming.hpp"
#include "game/PlayerData.hpp"
#include "protocol/packets/ItemRegistryPacket.hpp"
#include "storage/MemoryStore.hpp"
#include "world/BlockStorage.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"

using namespace gc;
using namespace gc::test;

namespace {
    std::int32_t wheat(int growth) {
        return world::blockHash("minecraft:wheat", {{"growth", growth}});
    }
    std::int32_t farmland(int moisture) {
        return world::blockHash("minecraft:farmland", {{"moisturized_amount", moisture}});
    }

    // поле 7x7 високо в повітрі, посередині пшениця
    struct Field {
        static constexpr core::BlockPos MIDDLE{8, 100, 8};
        world::BlockStorage blocks{1};
        std::mt19937 random{1};

        explicit Field(int moisture) {
            for (int dx = -3; dx <= 3; ++dx) {
                for (int dz = -3; dz <= 3; ++dz) {
                    REQUIRE(blocks.setBlock(MIDDLE.x + dx, MIDDLE.y - 1, MIDDLE.z + dz, farmland(moisture)));
                }
            }
            sow(0, 0);
        }
        void sow(int dx, int dz) {
            REQUIRE(blocks.setBlock(MIDDLE.x + dx, MIDDLE.y, MIDDLE.z + dz, wheat(0)));
        }
        // скільки разів зі ста тисяч спроб пшениця підросла
        int grown() {
            int count = 0;
            for (int i = 0; i < 100'000; ++i) {
                blocks.setBlock(MIDDLE.x, MIDDLE.y, MIDDLE.z, wheat(0));
                game::tickCrop(blocks, MIDDLE, random);
                count += blocks.getBlock(MIDDLE.x, MIDDLE.y, MIDDLE.z) == wheat(1) ? 1 : 0;
            }
            return count;
        }
    };

    bool about(int count, int chances) {
        const int expected = 100'000 / chances;
        return count > expected * 9 / 10 && count < expected * 11 / 10;
    }

    // гравець стоїть на землі, поруч у (10, 15, 8) грядка
    struct Farm {
        static constexpr protocol::Vec3 GROUND{8.5f, 16.f, 8.5f};
        static constexpr int X = 10, Z = 8;

        explicit Farm(game::GameMode mode = game::GameMode::SURVIVAL) {
            auto data = game::newPlayer();
            data.mode = mode;
            data.inventory.put(0, world::itemId("minecraft:wheat_seeds"), 5);
            data.inventory.put(1, world::itemId("minecraft:iron_hoe"), 1);
            data.inventory.put(2, world::itemId("minecraft:wheat"), 3);
            store->put({{game::playerKey("1"), game::packPlayer(data)}});
            server = std::make_unique<server::Server>(store, std::make_shared<BareHills>());
            player.join(*server);
            player.move(GROUND);
            player.hold(1);
            server->tick();
            player.click(X, 15, Z, 1, 1);
            server->tick();
            player.hold(8);
            server->tick();
            player.take();
        }
        std::vector<Received> tick(int count = 1) {
            for (int i = 0; i < count; ++i) {
                server->tick();
            }
            return player.take();
        }
        void sow() {
            player.click(X, 15, Z, 1, 0);
            REQUIRE(shownBlocks(tick()) == std::vector<ShownBlock>{{X, 16, Z, wheat(0)}});
        }
        std::vector<Received> dig(int y, int ticks) {
            player.move(GROUND, {{.action = BlockAction::START, .x = X, .y = y, .z = Z, .face = 1}});
            tick(ticks);
            player.move(GROUND, {{.action = BlockAction::DESTROY, .x = X, .y = y, .z = Z, .face = 1}});
            return tick();
        }
        int count(std::string_view name) {
            int total = 0;
            for (int slot = 0; slot < 36; ++slot) {
                const auto& stack = player.session->player().inventory().at(slot);
                total += stack.id == world::itemId(name) ? stack.count : 0;
            }
            return total;
        }

        std::shared_ptr<storage::MemoryStore> store = std::make_shared<storage::MemoryStore>();
        std::unique_ptr<server::Server> server;
        Client player{"Перший", "1"};
    };
}  // namespace

TEST_CASE("пшениця: шанс підрости залежить від грядки й сусідів") {
    CHECK(about(Field{7}.grown(), 3));   // мокре поле, рослина одна
    CHECK(about(Field{0}.grown(), 7));   // суха грядка
    Field row{7};
    row.sow(1, 0);
    row.sow(-1, 0);
    CHECK(about(row.grown(), 3));  // рядок не заважає
    Field full{7};
    full.sow(1, 0);
    full.sow(0, 1);
    CHECK(about(full.grown(), 6));  // суцільне поле вдвічі повільніше
    Field corner{7};
    corner.sow(1, 1);
    CHECK(about(corner.grown(), 6));
}

TEST_CASE("пшениця росте до сьомої стадії й зупиняється") {
    Field field{7};
    int before = 0;
    for (int i = 0; i < 1000; ++i) {
        game::tickCrop(field.blocks, Field::MIDDLE, field.random);
        const int now = field.blocks.types().find(field.blocks.getBlock(8, 100, 8))->index;
        REQUIRE((now == before || now == before + 1));
        before = now;
    }
    CHECK(field.blocks.getBlock(8, 100, 8) == wheat(7));
    game::tickCrop(field.blocks, {8, 99, 8}, field.random);  // грядку цей тік не чіпає
    CHECK(field.blocks.getBlock(8, 99, 8) == farmland(7));
}

TEST_CASE("суха грядка під пшеницею не стає землею") {
    Field field{0};
    game::tickFarmland(field.blocks, {8, 99, 8});
    CHECK(field.blocks.getBlock(8, 99, 8) == farmland(0));
    game::tickFarmland(field.blocks, {9, 99, 8});
    CHECK(field.blocks.getBlock(9, 99, 8) == world::blocks::DIRT.hash);
}

TEST_CASE("насіння сіється згори на грядку й витрачається") {
    Farm farm;
    farm.sow();
    CHECK(farm.count("minecraft:wheat_seeds") == 4);

    farm.player.click(Farm::X, 15, Farm::Z, 1, 0);  // уже зайнято
    CHECK(shownBlocks(farm.tick()) == std::vector<ShownBlock>{{Farm::X, 16, Farm::Z, wheat(0)}});
    farm.player.click(9, 15, 8, 1, 0);  // трава
    CHECK(shownBlocks(farm.tick()) == std::vector<ShownBlock>{{9, 16, 8, world::airBlock()}});
    farm.player.click(9, 15, 8, 1, 2);  // сама пшениця не ставиться
    CHECK(shownBlocks(farm.tick()).empty());
    CHECK(farm.count("minecraft:wheat_seeds") == 4);
    CHECK(farm.count("minecraft:wheat") == 3);

    Farm creative{game::GameMode::CREATIVE};
    creative.sow();
    CHECK(creative.count("minecraft:wheat_seeds") == 5);
}

TEST_CASE("молода пшениця віддає одну насінину й не зношує мотику") {
    Farm farm;
    farm.sow();
    farm.player.hold(1);
    farm.tick();
    const auto wear = farm.player.session->player().inventory().at(1).damage;
    CHECK(shownBlocks(farm.dig(16, 0)) == std::vector<ShownBlock>{{Farm::X, 16, Farm::Z, world::airBlock()}});
    CHECK(farm.player.session->player().inventory().at(1).damage == wear);
    farm.player.move({10.5f, 16.f, 8.5f});
    farm.tick(40);
    CHECK(farm.count("minecraft:wheat_seeds") == 5);
    CHECK(farm.count("minecraft:wheat") == 3);
}

TEST_CASE("зламана грядка скидає пшеницю") {
    Farm farm;
    farm.sow();
    const auto shown = shownBlocks(farm.dig(15, 25));
    CHECK(std::ranges::count(shown, ShownBlock{Farm::X, 15, Farm::Z, world::airBlock()}) == 1);
    CHECK(std::ranges::count(shown, ShownBlock{Farm::X, 16, Farm::Z, world::airBlock()}) == 1);
    farm.player.move({10.5f, 15.f, 8.5f});
    farm.tick(40);
    CHECK(farm.count("minecraft:wheat_seeds") == 5);
    CHECK(farm.count("minecraft:dirt") == 1);
}

TEST_CASE("клієнт отримує ванільний опис насіння, а решта предметів без опису") {
    protocol::BinaryWriter w;
    protocol::ItemRegistryPacket{{{.name = "a", .id = 5}, {.name = "b", .id = 6, .crop = "minecraft:wheat"}}}.write(w);
    using namespace std::string_view_literals;
    constexpr auto EXPECTED =
            "\002\001a\005\000\000\004\012\000\000"
            "\001b\006\000\000\000"
            "\012\000\012\012components\012\016minecraft:seed\010\013crop_result\017minecraft:wheat\011\010pl"
            "ant_at\010\002\022minecraft:farmland\001\032plant_at_any_solid_surface\000\010\015plant_at_face"
            "\002up\000\000\000"sv;
    CHECK(std::string_view{reinterpret_cast<const char*>(w.data().data()), w.data().size()} == EXPECTED);
}


TEST_CASE("гравець стрибнув на грядку й витоптав її, а ходою ні") {
    const auto land = [](Farm& farm, float height) {
        constexpr float X = Farm::X + 0.5f;
        farm.player.move({X, 16.f + height, 8.5f});
        farm.player.move({X, 16.f, 8.5f});
        return shownBlocks(farm.tick());
    };
    const std::vector<ShownBlock> trampled{{Farm::X, 15, Farm::Z, world::blocks::DIRT.hash},
                                           {Farm::X, 16, Farm::Z, world::airBlock()}};
    Farm farm;
    farm.sow();
    CHECK(land(farm, 0.f).empty());
    CHECK(land(farm, 2.f) == trampled);
    CHECK(land(farm, 2.f).empty());  // тепер це звичайна земля

    Farm creative{game::GameMode::CREATIVE};  // сервер ще не відрізняє політ від падіння
    CHECK(land(creative, 2.f).empty());
}
