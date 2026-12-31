#include "server/Replication.hpp"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <unordered_map>

#include "Client.hpp"
#include "game/mobs/Mobs.hpp"

using namespace gc;
using namespace gc::test;

namespace {
    // клієнт у точці (0, 16, 0) і одна сутність навколо
    struct Fixture {
        entt::registry registry;
        entity::SpatialGrid grid;
        Client client;
        std::unordered_map<std::uint64_t, std::uint64_t> known;
        std::uint64_t tick = 0;

        entt::entity spawn(float x) {
            const auto e = registry.create();
            registry.emplace<entity::Position>(e, x, 16.f, 0.f);
            registry.emplace<entity::Velocity>(e, 0.f, 0.f, 0.f);
            registry.emplace<entity::NetworkActor>(e, 5u);
            game::mobs().build("minecraft:zombie", registry, e);
            return e;
        }

        std::vector<Received> run() {
            grid.rebuild(registry);
            server::replicate(registry, grid, {0.f, 16.f, 0.f}, *client.session, known, ++tick);
            client.session->flush();
            return client.take();
        }
    };
}  // namespace

TEST_CASE("моб з'являється, рухається, на межі не блимає і зникає") {
    Fixture f;
    const auto mob = f.spawn(34.f);
    const auto moveTo = [&](float x) {
        f.registry.get<entity::Position>(mob).x = x;
        return f.run();
    };
    CHECK(moveTo(34.f).empty());  // ще не підійшов
    CHECK(has(moveTo(31.f), PacketId::ADD_ACTOR));
    CHECK(has(moveTo(34.f), PacketId::MOVE_ACTOR_ABSOLUTE));  // уже видно
    CHECK(has(moveTo(37.f), PacketId::REMOVE_ACTOR));
    CHECK(f.known.empty());
}

TEST_CASE("видалена сутність зникає в клієнта") {
    Fixture f;
    const auto mob = f.spawn(5.f);
    f.run();
    f.registry.destroy(mob);
    const auto packets = f.run();
    REQUIRE(packets.size() == 1);
    CHECK(packets[0].id == PacketId::REMOVE_ACTOR);
    CHECK(packets[0].reader().varint() == 5);
}

TEST_CASE("предмет, що лежить, не займає мережу") {
    Fixture f;
    const auto e = f.spawn(5.f);
    auto& item = f.registry.emplace<entity::DroppedItem>(e, std::int16_t{1}, std::uint8_t{3});
    CHECK(has(f.run(), PacketId::ADD_ITEM_ACTOR));
    CHECK(has(f.run(), PacketId::MOVE_ACTOR_ABSOLUTE));

    item.moved = false;
    CHECK(f.run().empty());
    item.grown = true;
    CHECK(has(f.run(), PacketId::ACTOR_EVENT));  // стак побільшав
    item.count = 0;                              // щойно підібрали
    CHECK(has(f.run(), PacketId::REMOVE_ACTOR));
}

TEST_CASE("у різних сутностей різні UUID") {
    CHECK(server::uuidFor(1) != server::uuidFor(2));
    CHECK(server::uuidFor(0x0102)[15] == 0x02);
    CHECK(server::uuidFor(0x0102)[14] == 0x01);
}
