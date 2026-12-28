#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "Client.hpp"
#include "server/Replication.hpp"

using namespace gc;
using namespace gc::test;

namespace {
    constexpr int ADD = 1;
    constexpr int REMOVE = 2;
    constexpr int UPDATE = 3;

    struct ShownWaypoint {
        protocol::Uuid id;
        std::uint32_t fields;
        protocol::Vec3 position;
        std::string texture;
        std::uint32_t color;
        int action;
    };

    std::vector<ShownWaypoint> shownWaypoints(const std::vector<Received>& packets) {
        std::vector<ShownWaypoint> result;
        for (const auto& packet : packets) {
            if (packet.id != PacketId::LOCATOR_BAR) {
                continue;
            }
            auto r = packet.reader();
            for (auto left = r.varuint(); left > 0; --left) {
                ShownWaypoint shown;
                shown.id = r.uuid();
                shown.fields = r.le<std::uint32_t>();
                REQUIRE(r.boolean());
                CHECK(r.boolean());  // видима
                REQUIRE(r.boolean());
                shown.position = r.vec3();
                CHECK(r.varint() == 0);  // вимір
                REQUIRE(r.boolean());
                shown.texture = r.string();
                REQUIRE(r.boolean());
                CHECK(r.f32() == r.f32());
                REQUIRE(r.boolean());
                shown.color = r.le<std::uint32_t>();
                REQUIRE(r.boolean());
                CHECK_FALSE(r.boolean());  // позицію веде сервер
                REQUIRE_FALSE(r.boolean());
                shown.action = r.u8();
                result.push_back(shown);
            }
            CHECK(r.remaining() == 0);
        }
        return result;
    }

    // я в точці (0, 16, 0), сусід десь на осі X
    struct Fixture {
        Client client;
        std::unordered_map<std::uint64_t, server::SentWaypoint> sent;
        std::vector<server::PlayerView> players{
                {.id = 2, .name = "я", .position = {0.f, 16.f, 0.f}, .look = {}},
                {.id = 3, .name = "сусід", .position = {10.f, 16.f, 0.f}, .look = {}},
        };

        std::vector<ShownWaypoint> run() {
            server::replicateWaypoints(players, server::visibleIds(players), 2, *client.session, sent);
            client.session->flush();
            return shownWaypoints(client.take());
        }

        std::vector<ShownWaypoint> at(float x, float z = 0.f) {
            players[1].position = {x, 16.f, z};
            return run();
        }
    };
}  // namespace

TEST_CASE("позначка гравця: додається з усіма полями, себе на смужці немає") {
    Fixture f;
    const auto shown = f.run();
    REQUIRE(shown.size() == 1);
    CHECK(shown[0].action == ADD);
    CHECK(shown[0].id == server::uuidFor(3));
    CHECK(shown[0].fields == 0x3f);  // інакше клієнт позначку не покаже
    CHECK(shown[0].position.x == 10.f);
    CHECK(shown[0].texture == "textures/ui/locator_bar_dot_0");
    CHECK(shown[0].color >> 24 == 0xff);  // непрозора
    CHECK(f.run().empty());               // стоїть на місці: мовчимо
}

TEST_CASE("позначку видно і тоді, коли самого гравця клієнт не бачить") {
    Fixture f;
    const auto shown = f.at(5000.f);
    REQUIRE(shown.size() == 1);
    CHECK(shown[0].action == ADD);
    CHECK(shown[0].texture == "textures/ui/locator_bar_dot_3");
}

TEST_CASE("позначка оновлюється, коли помітно змінився напрямок або розмір") {
    Fixture f;
    f.at(100.f);
    CHECK(f.at(100.f, 1.f).empty());  // пів градуса
    auto shown = f.at(100.f, 3.f);
    REQUIRE(shown.size() == 1);
    CHECK(shown[0].action == UPDATE);
    CHECK(shown[0].fields == 0b1101);  // позиція, текстура, розмір
    CHECK(shown[0].position.z == 3.f);

    f.at(178.f);
    shown = f.at(180.f);  // зсув малий, але позначка вже інша
    REQUIRE(shown.size() == 1);
    CHECK(shown[0].texture == "textures/ui/locator_bar_dot_1");
}

TEST_CASE("позначка мертвого зникає, а після відродження повертається") {
    Fixture f;
    f.run();
    f.players[1].visible = false;
    auto shown = f.run();
    REQUIRE(shown.size() == 1);
    CHECK(shown[0].action == REMOVE);
    CHECK(f.run().empty());

    f.players[1].visible = true;
    shown = f.run();
    REQUIRE(shown.size() == 1);
    CHECK(shown[0].action == ADD);
}

TEST_CASE("гравці на сервері отримують позначки одне одного") {
    server::Server server;
    Client one{"Перший", "1"};
    Client two{"Другий", "2"};
    one.join(server);
    CHECK_FALSE(has(one.take(), PacketId::LOCATOR_BAR));  // наодинці смужки немає
    two.join(server);

    const auto seenByOne = shownWaypoints(one.take());
    const auto seenByTwo = shownWaypoints(two.take());
    REQUIRE(seenByOne.size() == 1);
    REQUIRE(seenByTwo.size() == 1);
    CHECK(seenByOne[0].action == ADD);
    CHECK(seenByTwo[0].action == ADD);
    CHECK(seenByOne[0].id != seenByTwo[0].id);

    two.session->close();
    server.tick();
    const auto after = shownWaypoints(one.take());
    REQUIRE(after.size() == 1);
    CHECK(after[0].action == REMOVE);
    CHECK(after[0].id == seenByOne[0].id);
}
