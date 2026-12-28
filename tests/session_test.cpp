#include <catch2/catch_test_macros.hpp>
#include <stdexcept>

#include "Client.hpp"
#include "protocol/packets/TextPacket.hpp"

using namespace gc;
using namespace gc::test;

TEST_CASE("пакети чекають на flush і приходять у тому самому порядку") {
    Client client;
    CHECK_FALSE(client.session->hasOutgoing());
    client.session->sendPacket(protocol::SystemTextPacket{"один"});
    client.session->sendPacket(protocol::SystemTextPacket{"два"});
    CHECK(client.session->hasOutgoing());
    CHECK(client.take().empty());

    client.session->flush();
    CHECK_FALSE(client.session->hasOutgoing());
    CHECK(shownTexts(client.take()) == std::vector<ShownText>{{"", "один"}, {"", "два"}});
}

TEST_CASE("kick одразу надсилає причину й закриває сесію") {
    Client client;
    client.session->kick(43, "причина");
    CHECK(client.session->isClosed());
    const auto packets = client.take();
    REQUIRE(packets.size() == 1);
    CHECK(packets[0].id == PacketId::DISCONNECT);
    auto r = packets[0].reader();
    CHECK(r.varint() == 43);
    CHECK_FALSE(r.boolean());
    CHECK(r.string() == "причина");
}

TEST_CASE("помилка надсилання не вилітає з flush") {
    server::Session session;
    session.sendPacket(protocol::SystemTextPacket{"в нікуди"});
    CHECK_NOTHROW(session.flush());  // відправника ще немає

    session.setSender([](const std::vector<std::byte>&) { throw std::runtime_error("канал закрито"); });
    session.sendPacket(protocol::SystemTextPacket{"у закритий канал"});
    CHECK_NOTHROW(session.flush());
}

TEST_CASE("дані гравця повертаються такими, якими їх поставили") {
    server::Session session;
    game::PlayerData data;
    data.position = {1.f, 20.f, 3.f};
    data.pitch = 10.f;
    data.yaw = 20.f;
    data.mode = game::GameMode::SURVIVAL;
    data.inventory.put(4, 1, 12);
    session.setPlayer(data);

    CHECK(session.savedPlayer().position.x == 1.f);  // клієнт ще не рухався: беремо спавн
    CHECK(session.savedPlayer().yaw == 20.f);
    CHECK(session.savedPlayer().mode == game::GameMode::SURVIVAL);
    CHECK(session.savedPlayer().inventory.at(4).count == 12);
    session.setPosition({5.f, 16.f, 5.f});
    CHECK(session.savedPlayer().position.x == 5.f);
}
