#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <map>

#include "game/Spawning.hpp"
#include "game/World.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"
#include "world/item/Recipes.hpp"

using namespace gc;

namespace {
    constexpr int DAY = 1'000;
    constexpr int NIGHT = 14'000;

    void run(game::World& world, int ticks, int time) {
        for (int i = 0; i < ticks; ++i) {
            world.setTime(time);
            world.tick(0.05f);
        }
    }

    entt::entity addSheep(game::World& world) {
        world.commands().push(game::SpawnMob{.position = {8.5f, 16.f, 8.5f}, .type = "minecraft:sheep"});
        run(world, 1, DAY);
        return *world.registry().view<const entity::Mob>().begin();
    }

    int sheepIn(const game::World& world) {
        int count = 0;
        for (auto [e, mob] : world.registry().view<const entity::Mob>().each()) {
            count += mob.type == "minecraft:sheep";
        }
        return count;
    }
}  // namespace

TEST_CASE("овечка не горить удень, не помічає гравця й не дає здачі") {
    game::World world{3};
    const auto sheep = addSheep(world);
    const auto player = world.addPlayer({10.5f, 16.f, 8.5f});
    world.setPrey(player, true);
    world.commands().push(game::HurtMob{.target = sheep, .damage = 1, .from = entity::Position{10.5f, 16.f, 8.5f}, .attacker = player});
    run(world, 200, DAY);
    const auto& registry = world.registry();
    REQUIRE(registry.valid(sheep));
    CHECK(registry.get<entity::Health>(sheep).points == 7);
    CHECK_FALSE(registry.any_of<entity::Burning, entity::Hunting>(sheep));
    CHECK(world.playerHits().empty());
}

TEST_CASE("з овечки випадає одна вовна й один чи два шматки баранини") {
    std::map<int, int> meat;
    for (std::uint32_t seed = 1; seed <= 20; ++seed) {
        game::World world{2, world::ChunkSource{}, seed};
        world.commands().push(game::HurtMob{.target = addSheep(world), .damage = 100});
        run(world, 2, DAY);
        int wool = 0;
        int mutton = 0;
        for (auto [e, item] : world.registry().view<const entity::DroppedItem>().each()) {
            wool += item.id == world::itemId("minecraft:white_wool") ? item.count : 0;
            mutton += item.id == world::itemId("minecraft:mutton") ? item.count : 0;
        }
        CHECK(wool == 1);
        ++meat[mutton];
    }
    CHECK(meat.size() == 2);
    CHECK(meat.contains(1));
    CHECK(meat.contains(2));
}

TEST_CASE("овечки з'являються вдень на траві, а вночі ні") {
    game::World world{8};
    world.addPlayer({8.5f, 16.f, 8.5f});
    run(world, 1000, NIGHT);
    CHECK(sheepIn(world) == 0);
    run(world, 3000, DAY);
    CHECK(sheepIn(world) >= 2);
    CHECK(sheepIn(world) <= 20);
}

TEST_CASE("трава для тварин: потрібні й трава, і світло") {
    game::World world{2};
    auto& blocks = world.blocks();
    const core::BlockPos at{.x = 8, .y = 16, .z = 8};
    CHECK(game::isLitGrass(blocks, at, false));
    CHECK_FALSE(game::isLitGrass(blocks, at, true));
    blocks.setBlock(8, 15, 8, world::blocks::STONE.hash);
    CHECK_FALSE(game::isLitGrass(blocks, at, false));
}

TEST_CASE("баранину можна посмажити й з'їсти") {
    const auto& items = world::items();
    REQUIRE(items.foodOf(world::itemId("minecraft:mutton")));
    CHECK(items.foodOf(world::itemId("minecraft:cooked_mutton"))->nutrition == 6);
}
