#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "BareHills.hpp"
#include "Client.hpp"
#include "game/BlockUse.hpp"
#include "game/PlayerData.hpp"
#include "game/World.hpp"
#include "storage/MemoryStore.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"
#include "world/item/Recipes.hpp"

using namespace gc;
using core::BlockPos;
using game::UseResult;
using world::airBlock;
using world::blocks::STONE;
using world::blocks::WATER;

namespace {
    constexpr int TOP = 1;
    constexpr int EAST = 5;
    constexpr BlockPos FLOOR{8, 100, 8};  // високо над землею, щоб рельєф не заважав
    constexpr BlockPos ABOVE{8, 101, 8};

    std::int16_t empty() {
        return world::itemId("minecraft:bucket");
    }
    std::int16_t full() {
        return world::itemId("minecraft:water_bucket");
    }

    // кам'яний майданчик у повітрі
    struct Yard {
        Yard() {
            for (int x = 0; x < 16; ++x) {
                for (int z = 0; z < 16; ++z) {
                    put({x, FLOOR.y, z}, STONE.hash);
                }
            }
            world.blocks().takeChanges();
            world.blocks().takeTouched();
        }

        void put(BlockPos at, std::int32_t block) {
            REQUIRE(world.blocks().setBlock(at.x, at.y, at.z, block));
        }
        void put(BlockPos at, std::string_view name) {
            put(at, world.blocks().types().find(name)->hash);
        }
        std::int32_t block(BlockPos at) const {
            return world.blocks().getBlock(at.x, at.y, at.z);
        }
        std::int32_t liquid(BlockPos at) const {
            return world.blocks().getLiquid(at.x, at.y, at.z);
        }
        game::UseOutcome use(BlockPos at, int face, std::int16_t item, bool sneaking = false, bool repeated = false) {
            return game::useBlock(world,
                                  {.at = at, .face = face, .item = item, .sneaking = sneaking, .repeated = repeated});
        }
        std::vector<game::Sound> sounds() {
            std::vector<game::Sound> result;
            for (const auto& event : world.events()) {
                if (const auto* made = std::get_if<game::SoundMade>(&event)) {
                    result.push_back(made->sound);
                }
            }
            world.events().clear();
            return result;
        }

        game::World world{1};
    };

    // гравець із відрами біля води на справжньому сервері
    struct Shore {
        static constexpr BlockPos POOL{10, 15, 8};    // вода врівень із землею
        static constexpr BlockPos GROUND{8, 15, 10};  // сюди виливаємо

        Shore(std::int16_t item, int count, game::GameMode mode = game::GameMode::SURVIVAL) {
            auto data = game::newPlayer();
            data.mode = mode;
            data.inventory.put(0, item, count);
            store->put({{game::playerKey("1"), game::packPlayer(data)}});
            player.join(server);
            player.move({8.5f, 16.f, 8.5f});
            server.tick();
            player.take();
        }

        std::vector<test::Received> click(BlockPos at, bool repeated = false) {
            player.click(at.x, at.y, at.z, TOP, 0, 0.f, repeated);
            server.tick();
            return player.take();
        }
        const world::ItemStack& slot(int index) const {
            return player.session->player().inventory().at(index);
        }

        std::shared_ptr<storage::MemoryStore> store = std::make_shared<storage::MemoryStore>();
        server::Server server{store, std::make_shared<test::BareHills>()};
        test::Client player{"Перший", "1"};
    };
}  // namespace

TEST_CASE("порожнє відро забирає джерело й стає повним") {
    Yard yard;
    yard.put(ABOVE, WATER.hash);
    const auto [result, restore, newItem] = yard.use(ABOVE, TOP, empty());
    CHECK(result == UseResult::ITEM_SWAPPED);
    CHECK(newItem == full());
    CHECK(yard.block(ABOVE) == airBlock());
    CHECK(yard.sounds() == std::vector{game::Sound::BUCKET_FILL});
}

TEST_CASE("течію, водоспад і камінь у відро не набрати") {
    Yard yard;
    const auto& types = yard.world.blocks().types();
    const auto& flowing = *types.find(world::blocks::FLOWING_WATER.hash);
    for (const int level : {1, 7, 8}) {
        CAPTURE(level);
        const auto water = types.with(flowing, {{.key = "liquid_depth", .value = level}});
        yard.put(ABOVE, water);
        CHECK(yard.use(ABOVE, TOP, empty()).result == UseResult::NOTHING);
        CHECK(yard.block(ABOVE) == water);
    }
    CHECK(yard.use(FLOOR, TOP, empty()).result == UseResult::NOTHING);
    CHECK(yard.sounds().empty());
}

TEST_CASE("повне відро виливає джерело поруч із блоком, і воно тече") {
    Yard yard;
    const auto [result, restore, newItem] = yard.use(FLOOR, TOP, full());
    CHECK(result == UseResult::ITEM_SWAPPED);
    CHECK(newItem == empty());
    CHECK(yard.block(ABOVE) == WATER.hash);
    CHECK(yard.block(FLOOR) == STONE.hash);
    CHECK(yard.sounds() == std::vector{game::Sound::BUCKET_EMPTY});
    for (int i = 0; i < 10; ++i) {
        yard.world.tick(0.05f);
    }
    CHECK(yard.block({9, 101, 8}) != airBlock());
}

TEST_CASE("забране джерело лишає по собі сухе місце") {
    Yard yard;
    yard.use(FLOOR, TOP, full());
    for (int i = 0; i < 60; ++i) {
        yard.world.tick(0.05f);
    }
    REQUIRE(yard.block({10, 101, 8}) != airBlock());
    REQUIRE(yard.use(ABOVE, TOP, empty()).result == UseResult::ITEM_SWAPPED);
    for (int i = 0; i < 300; ++i) {
        yard.world.tick(0.05f);
    }
    CHECK(yard.block(ABOVE) == airBlock());
    CHECK(yard.block({10, 101, 8}) == airBlock());
}

TEST_CASE("вода не виливається в зайняте місце й у повітря") {
    Yard yard;
    yard.put({9, 101, 8}, STONE.hash);
    yard.put(ABOVE, STONE.hash);
    const auto refused = yard.use(ABOVE, EAST, full());
    CHECK(refused.result == UseResult::REFUSED);
    CHECK(refused.restore == std::vector{ABOVE, BlockPos{9, 101, 8}});
    CHECK(yard.use({8, 110, 8}, TOP, full()).result == UseResult::REFUSED);
    CHECK(yard.block({8, 110, 8}) == airBlock());
    CHECK(yard.sounds().empty());
}

TEST_CASE("вода з відра змиває траву, і та не лишається під нею") {
    Yard yard;
    yard.put(FLOOR, "minecraft:grass_block");
    yard.put(ABOVE, "minecraft:short_grass");
    CHECK(yard.use(ABOVE, TOP, full()).result == UseResult::ITEM_SWAPPED);  // клац по самій траві
    CHECK(yard.block(ABOVE) == WATER.hash);
    CHECK(yard.block({8, 102, 8}) == airBlock());
}

TEST_CASE("листя стає мокрим від відра, а порожнім відром воду можна забрати") {
    Yard yard;
    yard.put(ABOVE, "minecraft:oak_leaves");
    const auto leaves = yard.block(ABOVE);
    yard.world.blocks().takeChanges();

    REQUIRE(yard.use(ABOVE, TOP, full()).result == UseResult::ITEM_SWAPPED);
    CHECK(yard.block(ABOVE) == leaves);
    CHECK(yard.liquid(ABOVE) == WATER.hash);
    CHECK(yard.block({8, 102, 8}) == airBlock());
    const auto changes = yard.world.blocks().takeChanges();
    REQUIRE(changes.size() == 1);
    CHECK(changes[0].layer == 1);
    CHECK(yard.world.blocks().beginSave().size() > 0);  // чанк піде в збереження

    // уже мокре: друге відро ллється поруч
    REQUIRE(yard.use(ABOVE, TOP, full()).result == UseResult::ITEM_SWAPPED);
    CHECK(yard.block({8, 102, 8}) == WATER.hash);

    const auto taken = yard.use(ABOVE, TOP, empty());
    CHECK(taken.result == UseResult::ITEM_SWAPPED);
    CHECK(taken.newItem == full());
    CHECK(yard.liquid(ABOVE) == airBlock());
    CHECK(yard.block(ABOVE) == leaves);
}

TEST_CASE("клац відром по скрині її відкриває, а навпочіпки заливає") {
    Yard yard;
    yard.put(ABOVE, "minecraft:chest");
    CHECK(yard.use(ABOVE, TOP, full()).result == UseResult::WINDOW);
    CHECK(yard.use(ABOVE, TOP, full(), true).result == UseResult::ITEM_SWAPPED);
    CHECK(yard.liquid(ABOVE) == WATER.hash);
}

TEST_CASE("поки кнопку тримають, відро не переливає туди й назад") {
    Yard yard;
    yard.put(ABOVE, WATER.hash);
    CHECK(yard.use(ABOVE, TOP, empty(), false, true).result == UseResult::REFUSED);
    CHECK(yard.block(ABOVE) == WATER.hash);
    CHECK(yard.use(FLOOR, TOP, full(), false, true).result == UseResult::REFUSED);
}

TEST_CASE("setLiquid не чіпає блоки, що не бувають мокрими, і незавантажені чанки") {
    Yard yard;
    auto& blocks = yard.world.blocks();
    CHECK_FALSE(blocks.setLiquid(FLOOR.x, FLOOR.y, FLOOR.z, WATER.hash));
    CHECK_FALSE(blocks.setLiquid(100000, 100, 0, WATER.hash));
    CHECK_FALSE(blocks.setLiquid(8, 5000, 8, WATER.hash));
    CHECK(blocks.takeChanges().empty());
}

TEST_CASE("гравець набирає й виливає воду одним відром") {
    Shore shore{empty(), 1};
    // яма з водою
    shore.player.session->player().setMode(game::GameMode::CREATIVE);
    shore.player.breakBlock(Shore::POOL.x, Shore::POOL.y, Shore::POOL.z);
    shore.server.tick();
    shore.player.session->player().setMode(game::GameMode::SURVIVAL);
    shore.player.take();
    REQUIRE(shore.slot(0).id == empty());

    // води ще немає: клац по дну ями нічого не дає
    const auto nothing = shore.click({Shore::POOL.x, Shore::POOL.y - 1, Shore::POOL.z});
    CHECK(shownBlocks(nothing).empty());
    CHECK(shore.slot(0).id == empty());

    shore.player.session->player().inventory().put(0, full(), 1);
    const auto poured = shore.click({Shore::POOL.x, Shore::POOL.y - 1, Shore::POOL.z});
    CHECK(shownBlocks(poured) ==
          std::vector<test::ShownBlock>{{Shore::POOL.x, Shore::POOL.y, Shore::POOL.z, WATER.hash}});
    CHECK(test::has(poured, protocol::PacketId::LEVEL_SOUND));
    CHECK(test::has(poured, protocol::PacketId::INVENTORY_CONTENT));
    CHECK(shore.slot(0).id == empty());

    shore.click(Shore::POOL, true);  // кнопку ще тримають
    CHECK(shore.slot(0).id == empty());

    const auto filled = shore.click(Shore::POOL);
    CHECK(shownBlocks(filled) ==
          std::vector<test::ShownBlock>{{Shore::POOL.x, Shore::POOL.y, Shore::POOL.z, airBlock()}});
    CHECK(shore.slot(0).id == full());
    CHECK(shore.slot(0).count == 1);
}

TEST_CASE("у творчості відро не міняється") {
    Shore shore{full(), 1, game::GameMode::CREATIVE};
    CHECK_FALSE(shownBlocks(shore.click(Shore::GROUND)).empty());
    CHECK(shore.slot(0).id == full());
}

TEST_CASE("зі стака порожніх відер повне йде в інший слот, а як місця немає, то на землю") {
    game::Inventory inventory;
    inventory.put(0, empty(), 3);
    inventory.replaceOne(0, full());
    CHECK(inventory.at(0).count == 2);
    CHECK(inventory.at(0).id == empty());
    CHECK(inventory.at(1).id == full());

    for (int slot = 1; slot < game::Inventory::SLOTS; ++slot) {
        inventory.put(slot, world::itemId("minecraft:stone"), 64);
    }
    inventory.replaceOne(0, full());
    CHECK(inventory.at(0).count == 1);
    const auto dropped = inventory.takeDropped();
    REQUIRE(dropped.size() == 1);
    CHECK(dropped[0].id == full());

    inventory.replaceOne(0, full());  // останнє міняється на місці
    CHECK(inventory.at(0).id == full());
    CHECK(inventory.at(0).count == 1);
    inventory.clear(0);
    inventory.replaceOne(0, full());  // порожній слот нічого не дає
    CHECK(inventory.at(0).empty());
}

TEST_CASE("відро крафтиться з трьох зливків заліза на верстаку") {
    const auto& all = world::recipes().all();
    const auto recipe = std::ranges::find(all, empty(), &world::Recipe::output);
    REQUIRE(recipe != all.end());
    CHECK(recipe->count == 1);
    CHECK(recipe->width == 3);
    CHECK(recipe->height == 2);
    CHECK(world::items().maxStack(empty()) == 16);
    CHECK(world::items().maxStack(full()) == 1);
}
