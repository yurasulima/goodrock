#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <string>

#include "Client.hpp"
#include "core/Process.hpp"
#include "server/TickStats.hpp"

using namespace gc;
using namespace gc::test;

namespace {
    std::chrono::steady_clock::time_point at(int milliseconds) {
        return std::chrono::steady_clock::time_point{} + std::chrono::milliseconds{milliseconds};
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
    CHECK(texts[0].message.contains("Гравців: 2, мобів: 7, предметів на землі: 0"));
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
