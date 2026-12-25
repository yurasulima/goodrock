#include "entity/Movement.hpp"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>

#include "entity/Components.hpp"
#include "world/block/Blocks.hpp"

using namespace gc;

TEST_CASE("моб падає і стає на землю") {
    const world::BlockStorage blocks{1};
    entt::registry registry;
    const auto e = registry.create();
    registry.emplace<entity::Position>(e, 0.5f, 20.f, 0.5f);
    registry.emplace<entity::Velocity>(e, 0.f, 0.f, 0.f);

    for (int i = 0; i < 40; ++i) {
        entity::move(registry, blocks, 0.05f);
    }
    CHECK(registry.get<entity::Position>(e).y == 16.f);
}

TEST_CASE("моб не виходить за край завантаженого світу") {
    const world::BlockStorage blocks{0};  // один чанк: x і z від 0 до 15
    entt::registry registry;
    const auto e = registry.create();
    registry.emplace<entity::Position>(e, 15.5f, 16.f, 8.f);
    registry.emplace<entity::Velocity>(e, 2.f, 0.f, 0.f);  // іде просто до краю

    for (int i = 0; i < 100; ++i) {
        entity::move(registry, blocks, 0.05f);
    }
    const auto& p = registry.get<entity::Position>(e);
    CHECK(p.x < 16.f);
    CHECK(p.y == 16.f);
}

namespace {
    // рівна земля на y = 15 і одна сутність на ній
    struct Fixture {
        world::BlockStorage blocks{1};
        entt::registry registry;

        entt::entity spawn(entity::Position position, entity::Velocity velocity) {
            const auto e = registry.create();
            registry.emplace<entity::Position>(e, position);
            registry.emplace<entity::Velocity>(e, velocity);
            return e;
        }
    };
}  // namespace

TEST_CASE("моб розвертається біля стіни") {
    for (const int height : {16, 17}) {  // стіна на рівні ніг або голови
        CAPTURE(height);
        Fixture f;
        f.blocks.setBlock(10, height, 8, world::blocks::STONE.hash);
        const auto e = f.spawn({8.5f, 16.f, 8.5f}, {2.f, 0.f, 0.f});
        for (int i = 0; i < 20; ++i) {
            entity::move(f.registry, f.blocks, 0.05f);
        }
        CHECK(f.registry.get<entity::Position>(e).x < 10.f);
        CHECK(f.registry.get<entity::Velocity>(e).x == -2.f);
    }
}

TEST_CASE("моб не пролітає крізь тонку підлогу на великій швидкості") {
    Fixture f;
    for (int y = 0; y < 15; ++y) {
        f.blocks.setBlock(8, y, 8, world::airBlock());  // лишився один шар трави
    }
    const auto e = f.spawn({8.5f, 300.f, 8.5f}, {});
    for (int i = 0; i < 600; ++i) {
        entity::move(f.registry, f.blocks, 0.05f);
    }
    CHECK(f.registry.get<entity::Position>(e).y == 16.f);
}

TEST_CASE("засипаний предмет виштовхується нагору") {
    Fixture f;
    const auto e = f.spawn({8.5f, 16.2f, 8.5f}, {});
    f.registry.emplace<entity::DroppedItem>(e, std::int16_t{1}, std::uint8_t{1});
    f.blocks.setBlock(8, 16, 8, world::blocks::STONE.hash);
    for (int i = 0; i < 20; ++i) {
        entity::moveItems(f.registry, f.blocks, 0.05f);
    }
    CHECK(f.registry.get<entity::Position>(e).y == 17.f);
    CHECK_FALSE(f.registry.get<entity::DroppedItem>(e).moved);
}

TEST_CASE("move не чіпає предмети, а moveItems мобів") {
    Fixture f;
    const auto mob = f.spawn({4.5f, 20.f, 4.5f}, {});
    const auto item = f.spawn({6.5f, 20.f, 6.5f}, {});
    f.registry.emplace<entity::DroppedItem>(item, std::int16_t{1}, std::uint8_t{1});
    entity::move(f.registry, f.blocks, 0.05f);
    CHECK(f.registry.get<entity::Position>(mob).y < 20.f);
    CHECK(f.registry.get<entity::Position>(item).y == 20.f);
    const float before = f.registry.get<entity::Position>(mob).y;
    entity::moveItems(f.registry, f.blocks, 0.05f);
    CHECK(f.registry.get<entity::Position>(mob).y == before);
    CHECK(f.registry.get<entity::Position>(item).y < 20.f);
}
