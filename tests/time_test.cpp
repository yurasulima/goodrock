#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <memory>
#include <string_view>
#include <vector>

#include "Client.hpp"
#include "game/World.hpp"
#include "game/WorldTime.hpp"
#include "server/LevelStore.hpp"
#include "storage/MemoryStore.hpp"

using namespace gc;
using namespace gc::test;

namespace {
    // усі години, які сервер показав клієнту
    std::vector<std::int64_t> shownTimes(const std::vector<Received>& packets) {
        std::vector<std::int64_t> result;
        for (const auto& packet : packets) {
            if (packet.id == PacketId::SET_TIME) {
                auto r = packet.reader();
                result.push_back(r.varint());
                CHECK(r.remaining() == 0);
            }
        }
        return result;
    }

    std::shared_ptr<storage::MemoryStore> storeWithTime(std::int64_t time) {
        auto store = std::make_shared<storage::MemoryStore>();
        tf::Executor executor{1};
        server::LevelStore level{store};
        level.save(executor, {.time = time});
        executor.wait_for_all();
        return store;
    }
}  // namespace

TEST_CASE("команда /time розуміє назви, числа й add") {
    const auto after = [](std::string_view text, std::int64_t now) -> std::int64_t {
        const auto change = game::parseTimeChange(text);
        return change ? change->apply(now) : -1;
    };
    CHECK(after("set day", 5) == 1'000);
    CHECK(after("set noon", 5) == 6'000);
    CHECK(after("set night", 5) == 13'000);
    CHECK(after("set midnight", 5) == 18'000);
    CHECK(after("set 0", 5) == 0);
    CHECK(after("set 30000", 5) == 30'000);
    CHECK(after("add 1000", 5) == 1'005);
    CHECK(after("add 1000000000", 5) == game::MAX_TIME);
    for (const auto* bad : {"", "set", "set ", "add", "add day", "set 5x", "set -5", "set ранок", "query",
                            "set 99999999999999999999", "set 1000000001"}) {
        CAPTURE(bad);
        CHECK_FALSE(game::parseTimeChange(bad));
    }
}

TEST_CASE("час у світі йде на одиницю за тік") {
    game::World world{0};
    CHECK(world.time() == 0);
    world.setTime(23'999);
    world.tick(0.05f);
    world.tick(0.05f);
    CHECK(world.time() == 24'001);  // доби не обнуляються: за ними клієнт рахує фазу Місяця
    world.setTime(-5);
    CHECK(world.time() == 0);
}

TEST_CASE("новий гравець одразу бачить справжній час") {
    server::Server server{storeWithTime(5'000)};
    Client client;
    client.join(server);
    const auto packets = client.take();

    const auto start = std::ranges::find(packets, PacketId::START_GAME, &Received::id);
    REQUIRE(start != packets.end());
    BinaryWriter time;  // сервер відповідає на вхід у першому ж тіку
    time.le(std::uint64_t{5'000});
    CHECK_FALSE(std::ranges::search(start->body, time.data()).empty());

    const auto times = shownTimes(packets);
    REQUIRE_FALSE(times.empty());
    CHECK(times.front() >= 5'000);
    CHECK(times.front() < 25'000);
}

TEST_CASE("час звіряється раз на 200 тіків, а не щотіка") {
    server::Server server;
    Client client;
    client.join(server);
    client.take();
    for (int i = 0; i < 400; ++i) {
        server.tick();
    }
    const auto times = shownTimes(client.take());
    REQUIRE(times.size() == 2);
    CHECK(times[1] - times[0] == 200);
}

TEST_CASE("/time міняє час усім, а відповідає лише тому, хто просив") {
    server::Server server;
    Client client{"Перший", "1"};
    Client other{"Другий", "2"};
    client.join(server);
    other.join(server);
    client.take();
    other.take();

    client.command("/time set night");
    server.tick();
    auto packets = client.take();
    CHECK(shownTimes(packets) == std::vector<std::int64_t>{13'000});
    CHECK(shownTexts(packets) == std::vector<ShownText>{{"", "Час: 13000"}});
    packets = other.take();
    CHECK(shownTimes(packets) == std::vector<std::int64_t>{13'000});
    CHECK(shownTexts(packets).empty());

    client.command("/time add 100");
    server.tick();
    CHECK(shownTimes(client.take()) == std::vector<std::int64_t>{13'101});  // один тік уже минув

    client.command("/time set колись");
    server.tick();
    packets = client.take();
    CHECK(shownTimes(packets).empty());
    CHECK(shownTexts(packets).size() == 1);
}

TEST_CASE("час переживає перезапуск сервера") {
    const auto store = std::make_shared<storage::MemoryStore>();
    {
        server::Server server{store};
        Client client;
        client.join(server);
        client.command("/time set midnight");
        server.tick();
        server.stop();
    }
    CHECK(server::LevelStore{store}.load().time == 18'001);

    server::Server server{store};
    for (int i = 0; i < 100; ++i) {
        server.tick();  // тепер без зупинки: звичайне збереження раз на 100 тіків
    }
    server.stop();
    CHECK(server::LevelStore{store}.load().time == 18'101);
}

TEST_CASE("час зберігається і без зупинки сервера") {
    const auto store = std::make_shared<storage::MemoryStore>();
    server::Server server{store};
    for (int i = 0; i < 100; ++i) {
        server.tick();
    }
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{10};
    while (!store->get(server::LevelStore::KEY) && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds{1});  // пише фоновий потік
    }
    CHECK(server::LevelStore{store}.load().time == 100);  // запис іде після світу, тож сотий тік зберігає вже свій час
}

TEST_CASE("зіпсований запис світу не заважає запуску, а копія лишається") {
    const auto store = std::make_shared<storage::MemoryStore>();
    const storage::Bytes bytes{99, 1, 2, 3};
    store->put({{server::LevelStore::KEY, bytes}});
    CHECK(server::LevelStore{store}.load().time == 0);
    CHECK(store->get("broken:level") == bytes);

    store->put({{server::LevelStore::KEY, storage::Bytes{}}});  // порожній запис теж не вбиває
    CHECK(server::LevelStore{store}.load().time == 0);
}
