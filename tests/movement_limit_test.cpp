#include <catch2/catch_test_macros.hpp>

#include "game/MovementLimit.hpp"

using gc::entity::Position;
using gc::game::MovementLimit;

TEST_CASE("звичайний політ і падіння дозволені") {
    MovementLimit limit;
    Position p{0.f, 300.f, 0.f};
    for (int i = 0; i < 90; ++i) {
        const Position next{p.x + 1.1f, p.y - 3.92f, p.z};
        REQUIRE(limit.allow(p, next));
        p = next;
    }
}

TEST_CASE("лаг на секунду дозволений, телепорт ні") {
    MovementLimit limit;
    CHECK(limit.allow({0.f, 0.f, 0.f}, {22.f, 0.f, 0.f}));
    CHECK_FALSE(limit.allow({22.f, 0.f, 0.f}, {1000.f, 0.f, 0.f}));
    CHECK(limit.allow({22.f, 0.f, 0.f}, {23.f, 0.f, 0.f}));  // після відмови рухатися можна
}

TEST_CASE("постійно летіти надто швидко не можна") {
    MovementLimit limit;
    float x = 0.f;
    int denied = 0;
    for (int i = 0; i < 100; ++i) {
        if (limit.allow({x, 0.f, 0.f}, {x + 5.f, 0.f, 0.f})) {
            x += 5.f;
        } else {
            ++denied;
        }
    }
    CHECK(denied > 0);
    CHECK(x <= 40.f + 100 * 2.f);
}
