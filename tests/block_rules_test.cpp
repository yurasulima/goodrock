#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <string_view>
#include <variant>
#include <vector>

#include "game/BlockBreak.hpp"
#include "game/BlockUse.hpp"
#include "game/World.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"

using namespace gc;
using core::BlockPos;
using game::UseResult;

// Правила кліків і ламання без сервера, клієнта й пакетів
namespace {
    constexpr BlockPos GROUND{8, 15, 8};
    constexpr BlockPos ABOVE{8, 16, 8};
    constexpr int TOP = 1;

    struct Fixture {
        Fixture() {
            for (int x = 6; x <= 10; ++x) {
                for (int z = 6; z <= 10; ++z) {
                    put({x, 14, z}, "minecraft:stone");
                    put({x, 15, z}, "minecraft:dirt");
                    for (int y = 16; y <= 20; ++y) {
                        put({x, y, z}, "minecraft:air");
                    }
                }
            }
        }

        std::int32_t hashOf(std::string_view name) const {
            return world.blocks().types().find(name)->hash;
        }
        void put(BlockPos at, std::string_view name) {
            REQUIRE(world.blocks().setBlock(at.x, at.y, at.z, hashOf(name)));
        }
        std::int32_t at(BlockPos pos) const {
            return world.blocks().getBlock(pos.x, pos.y, pos.z);
        }
        std::string_view nameAt(BlockPos pos) const {
            const auto& types = world.blocks().types();
            return types.get<world::BlockType>(*types.find(at(pos)))->name;
        }

        game::UseOutcome use(BlockPos pos, int face, std::string_view item, bool sneaking = false) {
            const auto id = item.empty() ? std::int16_t{0} : world::itemId(item);
            return game::useBlock(
                    world, {.at = pos, .face = face, .item = id, .tool = world::items().toolOf(id), .sneaking = sneaking});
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

        // що випало на землю з минулого виклику
        std::vector<std::int16_t> drops() {
            std::vector<std::int16_t> result;
            for (const auto& command : world.commands().take()) {
                if (const auto* spawn = std::get_if<game::SpawnItem>(&command)) {
                    result.push_back(spawn->item.id);
                }
            }
            return result;
        }

        game::World world{1};
    };
}  // namespace

TEST_CASE("правила: звичайний блок ставиться поруч, а в зайняте місце ні") {
    Fixture f;
    CHECK(f.use(GROUND, TOP, "minecraft:stone").result == UseResult::ITEM_SPENT);
    CHECK(f.nameAt(ABOVE) == "minecraft:stone");

    const auto refused = f.use(GROUND, TOP, "minecraft:stone");
    CHECK(refused.result == UseResult::REFUSED);
    CHECK(refused.restore == std::vector{ABOVE});
    CHECK(f.sounds().empty());
}

TEST_CASE("правила: порожня рука й паличка нічого не роблять") {
    Fixture f;
    CHECK(f.use(GROUND, TOP, "").result == UseResult::NOTHING);
    CHECK(f.use(GROUND, TOP, "minecraft:stick").result == UseResult::NOTHING);
    CHECK(f.nameAt(GROUND) == "minecraft:dirt");
}

TEST_CASE("правила: інструмент змінює блок, зношується й звучить") {
    Fixture f;
    CHECK(f.use(GROUND, TOP, "minecraft:iron_shovel").result == UseResult::TOOL_WORN);
    CHECK(f.nameAt(GROUND) == "minecraft:grass_path");
    CHECK(f.sounds() == std::vector{game::Sound::ITEM_USED});

    CHECK(f.use(GROUND, TOP, "minecraft:iron_hoe").result == UseResult::TOOL_WORN);
    CHECK(f.nameAt(GROUND) == "minecraft:farmland");

    f.put(ABOVE, "minecraft:oak_log");
    CHECK(f.use(ABOVE, 2, "minecraft:iron_axe").result == UseResult::TOOL_WORN);
    CHECK(f.nameAt(ABOVE) == "minecraft:stripped_oak_log");
    CHECK(f.use(ABOVE, 2, "minecraft:iron_axe").result == UseResult::NOTHING);  // уже обтесана
}

TEST_CASE("правила: землю не обробляють знизу і під іншим блоком") {
    Fixture f;
    CHECK(f.use(GROUND, 0, "minecraft:iron_hoe").result == UseResult::NOTHING);
    f.put(ABOVE, "minecraft:stone");
    CHECK(f.use(GROUND, TOP, "minecraft:iron_hoe").result == UseResult::NOTHING);
    CHECK(f.use(GROUND, TOP, "minecraft:iron_shovel").result == UseResult::NOTHING);
    CHECK(f.nameAt(GROUND) == "minecraft:dirt");
}

TEST_CASE("правила: насіння лише на грядку") {
    Fixture f;
    CHECK(f.use(GROUND, TOP, "minecraft:wheat_seeds").result == UseResult::REFUSED);
    CHECK(f.at(ABOVE) == world::airBlock());
    f.put(GROUND, "minecraft:farmland");
    CHECK(f.use(GROUND, TOP, "minecraft:wheat_seeds").result == UseResult::ITEM_SPENT);
    CHECK(f.nameAt(ABOVE) == "minecraft:wheat");
}

TEST_CASE("правила: двері відчиняються обома половинами") {
    Fixture f;
    REQUIRE(f.use(GROUND, TOP, "minecraft:wooden_door").result == UseResult::ITEM_SPENT);
    const auto closed = f.at(ABOVE);

    CHECK(f.use(ABOVE, 2, "").result == UseResult::DONE);
    CHECK(f.at(ABOVE) != closed);
    CHECK(f.sounds() == std::vector{game::Sound::DOOR_OPEN});
    CHECK(f.use({8, 17, 8}, 2, "").result == UseResult::DONE);  // верхня половина
    CHECK(f.at(ABOVE) == closed);
    CHECK(f.sounds() == std::vector{game::Sound::DOOR_CLOSE});

    // місця для другої половини немає: клієнту треба повернути обидва блоки
    f.put({9, 17, 8}, "minecraft:stone");
    const auto refused = f.use({9, 15, 8}, TOP, "minecraft:wooden_door");
    CHECK(refused.result == UseResult::REFUSED);
    CHECK(refused.restore == std::vector{BlockPos{9, 16, 8}, BlockPos{9, 17, 8}});
}

TEST_CASE("правила: скриня просить вікно, а навпочіпки до неї чіпляють блок") {
    Fixture f;
    f.put(ABOVE, "minecraft:chest");
    CHECK(f.use(ABOVE, TOP, "minecraft:stone").result == UseResult::WINDOW);
    CHECK(f.use(ABOVE, TOP, "", true).result == UseResult::WINDOW);
    CHECK(f.use(ABOVE, TOP, "minecraft:stone", true).result == UseResult::ITEM_SPENT);
    CHECK(f.nameAt({8, 17, 8}) == "minecraft:stone");
}

TEST_CASE("правила: двері без підлоги випадають предметом") {
    Fixture f;
    REQUIRE(f.use(GROUND, TOP, "minecraft:wooden_door").result == UseResult::ITEM_SPENT);
    REQUIRE(game::removeBlock(f.world, GROUND));
    CHECK(f.at(ABOVE) == world::airBlock());
    CHECK(f.at({8, 17, 8}) == world::airBlock());
    CHECK(f.drops() == std::vector{world::itemId("minecraft:wooden_door")});

    REQUIRE(f.world.events().size() == 2);
    const auto& ground = std::get<game::BlockBroken>(f.world.events()[0]);
    const auto& door = std::get<game::BlockBroken>(f.world.events()[1]);
    CHECK(ground.at == GROUND);
    CHECK_FALSE(ground.collapsed);
    CHECK(door.at == ABOVE);
    CHECK(door.collapsed);
}

TEST_CASE("правила: зі скрині висипається вміст") {
    Fixture f;
    f.put(ABOVE, "minecraft:chest");
    auto* chest = f.world.blocks().editEntity(8, 16, 8);
    REQUIRE(chest);
    world::slotsOf(*chest)[5] = {.id = world::itemId("minecraft:stick"), .count = 3};
    REQUIRE(game::removeBlock(f.world, ABOVE));
    CHECK(f.drops() == std::vector{world::itemId("minecraft:stick")});
}

TEST_CASE("правила: копання триває стільки, скільки треба, і лише той самий блок") {
    Fixture f;
    const auto& blocks = f.world.blocks();
    CHECK_FALSE(game::startDigging(blocks, ABOVE, TOP, nullptr, 100));  // повітря

    const auto digging = game::startDigging(blocks, GROUND, TOP, nullptr, 100);
    REQUIRE(digging);
    CHECK(digging->ticks == 15);
    CHECK_FALSE(game::isDug(blocks, *digging, 110));
    CHECK(game::isDug(blocks, *digging, 111));  // 4 тіки пробачаємо
    f.put(GROUND, "minecraft:stone");
    CHECK_FALSE(game::isDug(blocks, *digging, 200));
}

TEST_CASE("правила: за межами світу нічого не ламається") {
    Fixture f;
    CHECK_FALSE(game::removeBlock(f.world, {5000, 15, 5000}));
    CHECK(f.world.events().empty());
}
