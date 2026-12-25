#include <array>
#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <cstdint>
#include <random>
#include <vector>

#include "Client.hpp"

using namespace gc;
using namespace gc::test;

namespace {
    constexpr std::array IDS{
            PacketId::TEXT,
            PacketId::PLAYER_AUTH_INPUT,
            PacketId::PLAYER_ACTION,
            PacketId::INVENTORY_TRANSACTION,
            PacketId::ITEM_STACK_REQUEST,
            PacketId::INTERACT,
            PacketId::CONTAINER_CLOSE,
            PacketId::COMMAND_REQUEST,
            PacketId::REQUEST_CHUNK_RADIUS,
            PacketId::PACKET_VIOLATION_WARNING,
            PacketId::RESOURCE_PACK_CLIENT_RESPONSE,
            PacketId::LOGIN,
            static_cast<PacketId>(1000),
    };
}  // namespace

TEST_CASE("випадкові байти від клієнта не валять сервер") {
    server::Server server;
    Client attacker{"Шкідник", "1"};
    Client neighbour{"Сусід", "2"};
    attacker.join(server);
    neighbour.join(server);

    std::mt19937 random{2026};
    for (int i = 0; i < 4000; ++i) {
        BinaryWriter w;
        const auto size = random() % 80;
        for (std::size_t n = 0; n < size; ++n) {
            // малі числа трапляються частіше: з ними читання заходить глибше
            w.u8(static_cast<std::uint8_t>(random() % 3 == 0 ? random() : random() % 4));
        }
        attacker.send(IDS[random() % IDS.size()], w);
        if (i % 20 == 0) {
            REQUIRE_NOTHROW(server.tick());
        }
    }
    neighbour.take();
    neighbour.chat("я ще тут");
    server.tick();
    CHECK(neighbour.session->isInGame());
    CHECK(has(neighbour.take(), PacketId::TEXT));
}

TEST_CASE("зіпсовані батчі сесія відкидає") {
    server::Session session;
    std::mt19937 random{7};
    for (int i = 0; i < 2000; ++i) {
        std::vector<std::byte> batch(random() % 64);
        for (auto& byte : batch) {
            byte = static_cast<std::byte>(random());
        }
        if (!batch.empty()) {
            batch[0] = i % 2 == 0 ? std::byte{0x00} : std::byte{0xff};  // «стиснуто» або ні
        }
        REQUIRE_NOTHROW(session.push(std::move(batch)));
    }
}
