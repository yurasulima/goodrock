#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <vector>

#include "game/Spawning.hpp"
#include "game/World.hpp"
#include "world/Light.hpp"

using namespace gc;

namespace {
    constexpr int NIGHT = 14'000;
    constexpr int DAY = 1'000;

    std::vector<entity::Position> monsters(const game::World& world) {
        std::vector<entity::Position> found;
        for (auto [e, position, natural, hunts] : world.registry().view<const entity::Position, const entity::Natural, const entity::Hunts>().each()) {
            found.push_back(position);
        }
        return found;
    }

    float distance(entity::Position a, entity::Position b) {
        return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z);
    }

    void run(game::World& world, int ticks, int time) {
        for (int i = 0; i < ticks; ++i) {
            world.setTime(time);
            world.tick(0.05f);
        }
    }
}  // namespace

TEST_CASE("удень надворі зомбі не з'являються, а вночі так") {
    game::World world{8};
    world.addPlayer({8.5f, 16.f, 8.5f});
    run(world, 2000, DAY);
    CHECK(monsters(world).empty());
    run(world, 2000, NIGHT);
    CHECK_FALSE(monsters(world).empty());
}

TEST_CASE("зомбі з'являються не ближче 24 блоків від гравця, на темній підлозі") {
    game::World world{8};
    const entity::Position player{8.5f, 16.f, 8.5f};
    world.addPlayer(player);
    std::size_t seen = 0;
    for (int i = 0; i < 1000; ++i) {
        world.setTime(NIGHT);
        world.tick(0.05f);
        const auto commands = world.commands().take();
        for (const auto& command : commands) {
            if (const auto* spawn = std::get_if<game::SpawnMob>(&command); spawn && spawn->type == "minecraft:zombie") {
                ++seen;
                CHECK(distance(spawn->position, player) >= 24.f);
                const core::BlockPos feet{static_cast<int>(std::floor(spawn->position.x)), static_cast<int>(spawn->position.y),
                                          static_cast<int>(std::floor(spawn->position.z))};
                CHECK(world.blocks().isSolid(feet.x, feet.y - 1, feet.z));
                CHECK_FALSE(world.blocks().isSolid(feet.x, feet.y, feet.z));
                CHECK_FALSE(world.blocks().isSolid(feet.x, feet.y + 1, feet.z));
                CHECK(world::blockLight(world.blocks(), feet) == 0);
            }
        }
    }
    CHECK(seen > 100);  // ми самі викидаємо команди, тож ліміт не заповнюється
}

TEST_CASE("монстрів навколо гравця небагато, скільки б тривала ніч") {
    game::World world{10};
    world.addPlayer({8.5f, 16.f, 8.5f});
    run(world, 3000, NIGHT);
    const auto all = monsters(world);
    CHECK(all.size() >= 8);
    CHECK(all.size() <= 40);
}

TEST_CASE("без гравців ніхто не з'являється, а хто був, той зникає") {
    game::World world{8};
    const auto player = world.addPlayer({8.5f, 16.f, 8.5f});
    run(world, 1000, NIGHT);
    REQUIRE_FALSE(monsters(world).empty());
    world.commands().push(game::Despawn{player});
    run(world, 3, NIGHT);
    CHECK(monsters(world).empty());
}

TEST_CASE("моби з server.json і модів не зникають самі") {
    game::World world{5};
    world.spawnMobs(10);
    run(world, 200, DAY);
    CHECK(world.registry().view<const entity::Mob>().size() == 10);
}

TEST_CASE("далекий зомбі зникає одразу, близький лишається") {
    game::World world{8};
    world.addPlayer({8.5f, 16.f, 8.5f});
    world.commands().push(game::SpawnMob{.position = {8.5f, 16.f, 12.5f}, .walks = false, .natural = entity::Natural{true}});
    world.commands().push(game::SpawnMob{.position = {8.5f, 16.f, 140.5f}, .walks = false, .natural = entity::Natural{true}});
    run(world, 3000, DAY);
    CHECK(monsters(world).size() == 1);
}
