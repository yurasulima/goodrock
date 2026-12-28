#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <stdexcept>
#include <thread>

#include "StarterKit.hpp"
#include "core/BinaryStream.hpp"
#include "game/PlayerData.hpp"
#include "server/PlayerStore.hpp"
#include "storage/MemoryStore.hpp"
#include "world/item/Items.hpp"

using namespace gc;

namespace {
    // перший запис не вдається, далі все гаразд
    class BrokenOnce final : public storage::KeyValueStore {
    public:
        std::optional<storage::Bytes> get(const std::string& key) const override {
            return memory.get(key);
        }
        void put(const std::vector<storage::Record>& records) override {
            if (std::exchange(broken, false)) {
                throw std::runtime_error("диск заповнений");
            }
            memory.put(records);
        }
        storage::MemoryStore memory;
        bool broken = true;
    };

    // запис гравця у форматі старої версії: тоді зношеності ще не було
    std::vector<std::uint8_t> oldRecord(const game::PlayerData& player, int version) {
        core::BinaryWriter w;
        w.u8(static_cast<std::uint8_t>(version));
        w.vec3(player.position);
        w.f32(player.pitch);
        w.f32(player.yaw);
        for (int slot = 0; slot < game::Inventory::SLOTS; ++slot) {
            w.varint(player.inventory.at(slot).id);
            w.u8(player.inventory.at(slot).count);
        }
        if (version >= 2) {
            w.u8(static_cast<std::uint8_t>(player.mode));
        }
        if (version >= 3) {
            w.u8(static_cast<std::uint8_t>(player.health));
        }
        return w.data();
    }
}  // namespace

TEST_CASE("дані гравця переживають запис і читання") {
    auto player = test::playerWithBlocks();
    player.position = {-100.5f, 40.f, 2000.25f};
    player.pitch = 12.f;
    player.yaw = -90.f;
    player.inventory.put(20, -183, 64);
    player.inventory.move(0, game::Inventory::CURSOR, 1);  // тримає мишкою

    const auto copy = game::unpackPlayer(game::packPlayer(player));
    CHECK(copy.position.x == -100.5f);
    CHECK(copy.position.z == 2000.25f);
    CHECK(copy.yaw == -90.f);
    CHECK(copy.inventory.at(20).id == -183);
    CHECK(copy.inventory.at(20).count == 64);
    CHECK(copy.inventory.at(0).id == 1);  // повернулося з курсора
    CHECK_THROWS(game::unpackPlayer({}));
}

TEST_CASE("режим гри зберігається, а старі записи читаються") {
    auto player = test::playerWithBlocks();
    player.mode = game::GameMode::SURVIVAL;
    auto data = game::packPlayer(player);
    CHECK(game::unpackPlayer(data).mode == game::GameMode::SURVIVAL);

    const auto old = game::unpackPlayer(oldRecord(player, 1));  // режиму там ще немає
    CHECK(old.hunger.food == game::Hunger::MAX);
    CHECK(old.mode == game::GameMode::CREATIVE);
    CHECK(old.inventory.at(0).id == 1);

    data[0] = 99;
    CHECK_THROWS(game::unpackPlayer(data));
}

TEST_CASE("здоров'я зберігається, а в старому записі воно повне") {
    auto player = test::playerWithBlocks();
    player.health = 7;
    CHECK(game::unpackPlayer(game::packPlayer(player)).health == 7);
    CHECK(game::unpackPlayer(oldRecord(player, 3)).health == 7);
    CHECK(game::unpackPlayer(oldRecord(player, 2)).health == game::MAX_HEALTH);
}

TEST_CASE("зношеність зберігається, а в старому записі інструмент цілий") {
    auto player = test::playerWithBlocks();
    player.inventory.put(5, world::itemId("minecraft:iron_pickaxe"), 1, 200);
    CHECK(game::unpackPlayer(game::packPlayer(player)).inventory.at(5).damage == 200);

    const auto old = game::unpackPlayer(oldRecord(player, 3));
    CHECK(old.inventory.at(5).id == world::itemId("minecraft:iron_pickaxe"));
    CHECK(old.inventory.at(5).damage == 0);
}

TEST_CASE("хто провалився під світ, з'явиться на спавні") {
    auto player = test::playerWithBlocks();
    player.position = {500.f, -200.f, 500.f};
    CHECK(game::unpackPlayer(game::packPlayer(player)).position.x == 8.f);
}

TEST_CASE("PlayerStore віддає свіже й повторює невдалий запис") {
    const auto disk = std::make_shared<BrokenOnce>();
    tf::Executor executor{1};
    server::PlayerStore store{disk};
    auto player = store.load("1");
    CHECK(player.inventory.at(0).empty());  // новий гравець приходить із порожніми руками

    player.position.x = 77.f;
    store.save("1", player);
    CHECK(store.load("1").position.x == 77.f);  // на диску ще немає

    store.update(executor);  // не вдасться
    executor.wait_for_all();
    store.update(executor);  // спробує ще раз
    executor.wait_for_all();
    server::PlayerStore restarted{disk};
    CHECK(restarted.load("1").position.x == 77.f);
}
