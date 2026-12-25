#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <stdexcept>
#include <thread>

#include "game/PlayerData.hpp"
#include "server/PlayerStore.hpp"
#include "storage/MemoryStore.hpp"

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
}  // namespace

TEST_CASE("дані гравця переживають запис і читання") {
    auto player = game::newPlayer();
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
    auto player = game::newPlayer();
    player.mode = game::GameMode::SURVIVAL;
    auto data = game::packPlayer(player);
    CHECK(game::unpackPlayer(data).mode == game::GameMode::SURVIVAL);

    data[0] = 1;  // запис першої версії: режиму й здоров'я в кінці немає
    data.resize(data.size() - 2);
    CHECK(game::unpackPlayer(data).mode == game::GameMode::CREATIVE);
    CHECK(game::unpackPlayer(data).inventory.at(0).id == 1);

    data[0] = 99;
    CHECK_THROWS(game::unpackPlayer(data));
}

TEST_CASE("здоров'я зберігається, а в старому записі воно повне") {
    auto player = game::newPlayer();
    player.health = 7;
    auto data = game::packPlayer(player);
    CHECK(game::unpackPlayer(data).health == 7);

    data[0] = 2;  // запис другої версії: здоров'я в кінці немає
    data.pop_back();
    CHECK(game::unpackPlayer(data).health == game::MAX_HEALTH);
}

TEST_CASE("хто провалився під світ, з'явиться на спавні") {
    auto player = game::newPlayer();
    player.position = {500.f, -200.f, 500.f};
    CHECK(game::unpackPlayer(game::packPlayer(player)).position.x == 8.f);
}

TEST_CASE("PlayerStore віддає свіже й повторює невдалий запис") {
    const auto disk = std::make_shared<BrokenOnce>();
    tf::Executor executor{1};
    server::PlayerStore store{disk};
    auto player = store.load("1");
    CHECK(player.inventory.at(0).id == 1);  // новий гравець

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
