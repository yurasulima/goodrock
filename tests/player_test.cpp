#include <catch2/catch_test_macros.hpp>
#include <cstdint>

#include "game/Player.hpp"
#include "world/item/Items.hpp"

using namespace gc;

// Гравець без сервера й мережі
namespace {
    game::Player survivor(int food = 10) {
        game::PlayerData data;
        data.mode = game::GameMode::SURVIVAL;
        data.hunger = {.food = food, .saturation = 0.f};
        data.inventory.put(0, world::itemId("minecraft:bread"), 3);
        data.inventory.put(1, world::itemId("minecraft:iron_pickaxe"), 1);
        return game::Player{data};
    }
}  // namespace

TEST_CASE("гравець: здоров'я не виходить за межі") {
    auto player = survivor();
    player.heal(5);
    CHECK(player.health() == game::MAX_HEALTH);
    player.hurt(7);
    CHECK(player.health() == game::MAX_HEALTH - 7);
    player.hurt(1000);
    CHECK(player.health() == 0);
    CHECK(player.isDead());
}

TEST_CASE("гравець: мертвого зберігаємо відродженим") {
    auto player = survivor(0);
    player.hurt(game::MAX_HEALTH);
    CHECK(player.data().health == game::MAX_HEALTH);
    CHECK(player.data().hunger.food == game::Hunger::MAX);
    CHECK(player.isDead());  // сам він від цього не ожив

    player.revive();
    CHECK(player.health() == game::MAX_HEALTH);
    CHECK(player.hunger().food == game::Hunger::MAX);
}

TEST_CASE("гравець: їсть лише той, хто дожував") {
    auto player = survivor();
    CHECK_FALSE(player.eatHeld(100));  // почав
    CHECK_FALSE(player.eatHeld(110));  // ще жує
    CHECK(player.eatHeld(132));
    CHECK(player.hunger().food == 15);
    CHECK(player.held().count == 2);

    player.hold(1);  // узяв інше й повернувся: жує спочатку
    player.hold(0);
    CHECK_FALSE(player.eatHeld(164));
    CHECK(player.held().count == 2);
}

TEST_CASE("гравець: у творчості нічого не витрачається") {
    auto player = survivor();
    player.setMode(game::GameMode::CREATIVE);
    player.consume(0);
    CHECK(player.held().count == 3);
    player.tire(100.f);
    CHECK(player.hunger().food == 10);
    CHECK_FALSE(player.eatHeld(1));
    player.hold(1);
    CHECK_FALSE(player.wearHeld());
    CHECK(player.held().damage == 0);

    player.setMode(game::GameMode::SURVIVAL);
    CHECK(player.wearHeld());
    CHECK(player.held().damage == 1);
}
