#include <catch2/catch_test_macros.hpp>

#include "server/Replication.hpp"

using namespace gc;

TEST_CASE("далеких гравців клієнт не бачить") {
    server::Session session;
    std::unordered_set<std::uint64_t> known;
    const auto at = [&](float x) {
        const std::vector<server::PlayerView> players{
                {.id = 2, .name = "я", .position = {0.f, 16.f, 0.f}, .look = {}},
                {.id = 3, .name = "сусід", .position = {x, 16.f, 0.f}, .look = {}},
        };
        server::replicatePlayers(players, 2, session, known);
        return known.contains(3);
    };

    CHECK_FALSE(at(100.f));
    CHECK_FALSE(at(70.f));  // ще не підійшов
    CHECK(at(60.f));
    CHECK(at(70.f));  // уже видно: на межі не блимає
    CHECK_FALSE(at(80.f));
    CHECK_FALSE(known.contains(2));  // самого себе немає
}
