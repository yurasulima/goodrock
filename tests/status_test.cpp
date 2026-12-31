#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <string>
#include <string_view>
#include <thread>

#include "Client.hpp"
#include "core/Process.hpp"
#include "core/Threads.hpp"
#include "server/TickStats.hpp"
#include "world/BlockStorage.hpp"

using namespace gc;
using namespace gc::test;

namespace {
    std::chrono::steady_clock::time_point at(int milliseconds) {
        return std::chrono::steady_clock::time_point{} + std::chrono::milliseconds{milliseconds};
    }

    // що сервер відповів на команду
    std::string answer(server::Server& server, Client& client, std::string_view command) {
        client.take();
        client.command(std::string{command});
        server.tick();
        const auto texts = shownTexts(client.take());
        REQUIRE(texts.size() == 1);
        return texts[0].message;
    }
}  // namespace

TEST_CASE("підсумок тіків: середнє, найгірший і TPS") {
    server::TickStats stats;
    CHECK(stats.summary().perSecond == 0);
    for (int i = 0; i < 100; ++i) {
        stats.add({.start = at(i * 50), .sessions = 1, .world = i == 70 ? 41. : 1.});
    }
    const auto summary = stats.summary();
    CHECK(summary.perSecond == Catch::Approx(20));
    CHECK(summary.average.sessions == Catch::Approx(1));
    CHECK(summary.average.world == Catch::Approx(1.4));
    CHECK(summary.p99 == Catch::Approx(2));
    CHECK(summary.worst.world == 41);
    CHECK(summary.worst.start == at(70 * 50));
}

TEST_CASE("запис на диск входить у час тіка") {
    server::TickStats stats;
    stats.add({.start = at(0), .sessions = 1, .saving = 5, .loading = 1});
    CHECK(stats.summary().average.saving == Catch::Approx(5));
    CHECK(stats.summary().worst.total() == Catch::Approx(6));  // loading вже всередині sessions
}

TEST_CASE("старі тіки через хвилину забуваються") {
    server::TickStats stats;
    stats.add({.start = at(0), .world = 500});
    for (int i = 1; i <= 1200; ++i) {
        stats.add({.start = at(i * 100), .world = 1});
    }
    CHECK(stats.summary().worst.world == 1);
    CHECK(stats.summary().perSecond == Catch::Approx(10));  // сервер не встигає
}

TEST_CASE("процес знає свою пам'ять і час процесора") {
    core::CpuMeter meter;
    const auto before = core::processUsage();
    CHECK(before.memory > 1024 * 1024);
    CHECK(before.peakMemory >= before.memory / 2);

    const auto start = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - start < std::chrono::milliseconds{100}) {
        // займаємо одне ядро
    }
    meter.update();
    CHECK(core::processUsage().cpuSeconds > before.cpuSeconds);
    CHECK(meter.load() > 0);
    CHECK(meter.load() < 110);
}

TEST_CASE("/os відповідає одним повідомленням лише тому, хто спитав") {
    server::Server server;
    server.spawnMobs(7);
    Client client{"Перший", "1"};
    Client other{"Другий", "2"};
    client.join(server);
    other.join(server);
    client.take();
    other.take();

    for (int i = 0; i < 50; ++i) {
        client.command("/os");  // навіть зі спамом одна відповідь за тік
    }
    server.tick();
    const auto texts = shownTexts(client.take());
    REQUIRE(texts.size() == 1);
    INFO(texts[0].message);
    CHECK(texts[0].author.empty());
    CHECK(texts[0].message.contains("Чанків: 81, ще вантажиться 0"));
    const std::string_view before = "Гравців: 2, мобів: ";
    const auto at = texts[0].message.find(before);
    REQUIRE(at != std::string::npos);
    CHECK(std::stoi(texts[0].message.substr(at + before.size())) >= 7);  // могли прийти ще й овечки
    CHECK(texts[0].message.contains("предметів на землі: 0"));
    CHECK(shownTexts(other.take()).empty());

    server.tick();
    CHECK(shownTexts(client.take()).empty());
}

TEST_CASE("playerCount рахує лише тих, хто вже в грі") {
    server::Server server;
    CHECK(server.playerCount() == 0);
    Client client{"Перший", "1"};
    client.join(server);
    CHECK(server.playerCount() == 1);

    client.session->close();
    server.tick();
    CHECK(server.playerCount() == 0);
}

TEST_CASE("справний сервер не вважає себе зламаним") {
    server::Server server;
    server.start();
    server.stop();
    CHECK_FALSE(server.crashed());
}

TEST_CASE("процес знає, скільки пам'яті на комп'ютері") {
    const auto memory = core::systemMemory();
    CHECK(memory.total > 0);
    CHECK(memory.available <= memory.total);
    CHECK(core::processUsage().privateMemory > 0);
}

TEST_CASE("лічильник потоків бачить назву, кількість і навантаження") {
    std::atomic<bool> stop = false;
    core::ThreadMeter meter;
    CHECK(meter.groups().empty());

    const auto work = [&stop] {
        core::nameThread("busy test");
        while (!stop) {
            // займаємо одне ядро
        }
    };
    std::thread first{work};
    std::thread second{work};
    std::this_thread::sleep_for(std::chrono::milliseconds{300});
    meter.update();
    stop = true;
    first.join();
    second.join();

    const auto groups = meter.groups();
    const auto it = std::ranges::find(groups, "busy test", &core::ThreadGroup::name);
    REQUIRE(it != groups.end());
    CHECK(it->count == 2);
    CHECK(it->load > 10);
    CHECK(it->load < 250);
}

TEST_CASE("/os ram показує, на що пішла пам'ять") {
    server::Server server;
    Client client{"Перший", "1"};
    client.join(server);
    const auto text = answer(server, client, "/os ram");
    INFO(text);
    CHECK(text.contains("Виділено для себе: "));
    CHECK(text.contains("чанки: "));
    CHECK_FALSE(text.contains("чанки: 0.0 МБ"));
    CHECK(text.contains("база: 0.0 МБ"));  // світ лише в пам'яті
}

TEST_CASE("/os chunks рахує чанки й куби") {
    server::Server server;
    Client client{"Перший", "1"};
    client.join(server);
    const auto text = answer(server, client, "/os chunks");
    INFO(text);
    CHECK(text.contains("У пам'яті: 81, "));
    CHECK(text.contains("Кубів 16x16x16: 1944, "));  // 81 чанк по 24
    CHECK(text.contains("Вантажаться: 0, "));
}

TEST_CASE("/os threads показує потоки сервера за назвами") {
    server::Server server;
    Client client{"Перший", "1"};
    client.join(server);
    CHECK(answer(server, client, "/os threads").contains("Ще рахую"));

    for (int i = 0; i < 100; ++i) {
        server.tick();
    }
    std::string text;
    for (int i = 0; i < 100 && !text.contains("background"); ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds{10});  // рахують у фоні
        text = answer(server, client, "/os threads");
    }
    INFO(text);
    CHECK(text.contains("background (чанки й запис на диск): 2 шт., "));
    CHECK(text.contains("parallel (допомагають тіку): "));
}

TEST_CASE("/os із незнайомим словом підказує, що можна написати") {
    server::Server server;
    Client client{"Перший", "1"};
    client.join(server);
    CHECK(answer(server, client, "/os щось").contains("Приклади: /os, /os ram"));
    CHECK(answer(server, client, "/os").contains("Докладніше: /os ram"));
}

TEST_CASE("облік чанків бачить зміни, воду й скрині") {
    world::BlockStorage blocks{0};
    const auto before = blocks.usage();
    CHECK(before.cubes == 24);
    CHECK(before.memory > 0);
    CHECK(before.modified == 0);
    CHECK(before.entities == 0);

    REQUIRE(blocks.setBlock(1, 100, 1, world::blockHash("minecraft:chest", {{"minecraft:cardinal_direction", "south"}})));
    const auto after = blocks.usage();
    CHECK(after.modified == 1);
    CHECK(after.entities == 1);
    CHECK(after.uniform == before.uniform - 1);
    CHECK(after.memory > before.memory);

    blocks.beginSave();
    CHECK(blocks.usage().modified == 0);
    CHECK(blocks.usage().saving == 1);
}
