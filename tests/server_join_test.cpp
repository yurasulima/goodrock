#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <memory>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "Client.hpp"
#include "StarterKit.hpp"
#include "game/PlayerData.hpp"
#include "protocol/packets/DisconnectPacket.hpp"
#include "storage/MemoryStore.hpp"

using namespace gc;
using namespace gc::test;

TEST_CASE("вхід: пакети йдуть у тому порядку, якого чекає клієнт") {
    server::Server server;
    Client client;
    client.join(server);

    std::vector<PacketId> order;
    for (const auto& packet : client.take()) {
        if (order.empty() || order.back() != packet.id) {
            order.push_back(packet.id);
        }
    }
    const std::vector expected{PacketId::PLAY_STATUS,
                               PacketId::RESOURCE_PACKS_INFO,
                               PacketId::JIGSAW_STRUCTURE_DATA,
                               PacketId::VOXEL_SHAPES,
                               PacketId::START_GAME,
                               PacketId::ITEM_REGISTRY,
                               PacketId::CHUNK_RADIUS_UPDATED,
                               PacketId::NETWORK_CHUNK_PUBLISHER_UPDATE,
                               PacketId::LEVEL_CHUNK,
                               PacketId::SET_ACTOR_DATA,
                               PacketId::UPDATE_ATTRIBUTES,
                               PacketId::SET_PLAYER_GAME_TYPE,
                               PacketId::UPDATE_ABILITIES,
                               PacketId::PLAY_STATUS,
                               PacketId::CREATIVE_CONTENT,
                               PacketId::INVENTORY_CONTENT};
    REQUIRE(order.size() >= expected.size());
    order.resize(expected.size());
    CHECK(order == expected);
    CHECK(client.session->isInGame());
}

TEST_CASE("при вході приходить увесь квадрат чанків, кожен один раз") {
    server::Server server;
    Client client;
    client.join(server, 4);

    std::vector<std::pair<std::int64_t, std::int64_t>> chunks;
    for (const auto& packet : client.take()) {
        if (packet.id == PacketId::LEVEL_CHUNK) {
            auto r = packet.reader();
            const auto x = r.varint();
            chunks.emplace_back(x, r.varint());
        }
    }
    CHECK(chunks.size() == 9 * 9);
    std::ranges::sort(chunks);
    CHECK(std::ranges::adjacent_find(chunks) == chunks.end());
    CHECK(chunks.front() == std::pair<std::int64_t, std::int64_t>{-4, -4});
    CHECK(chunks.back() == std::pair<std::int64_t, std::int64_t>{4, 4});
}

TEST_CASE("дальність огляду обмежена з обох боків") {
    const auto granted = [](int asked) {
        server::Server server;
        Client client;
        client.send(PacketId::LOGIN);
        client.acceptPacks();
        client.askRadius(asked);
        server.addSession(client.session);
        server.tick();
        return client.session->radius();
    };
    CHECK(granted(1000) == protocol::MAX_VIEW_RADIUS);
    CHECK(granted(-5) == 1);
    CHECK(granted(8) == 8);
}

TEST_CASE("до входу в гру дії не працюють") {
    server::Server server;
    Client client;
    client.askRadius(4);  // ще не було LOGIN
    client.chat("привіт");
    client.command("/gamemode survival");
    client.breakBlock(8, 15, 8);
    server.addSession(client.session);
    server.tick();
    CHECK(client.take().empty());
    CHECK(client.session->radius() == 0);
    CHECK(client.session->player().isCreative());
    CHECK(client.session->takeBreaks().empty());
}

TEST_CASE("гравці дізнаються про вхід і вихід одне одного") {
    server::Server server;
    Client one{"Перший", "1"};
    Client two{"Другий", "2"};
    one.join(server);
    one.take();
    two.join(server);

    const auto seenByOne = one.take();
    CHECK(countOf(seenByOne, PacketId::PLAYER_LIST) == 1);
    CHECK(countOf(two.take(), PacketId::PLAYER_LIST) == 1);
    CHECK(shownTexts(seenByOne) == std::vector<ShownText>{{"", "§eДругий приєднується до гри"}});
    CHECK(has(seenByOne, PacketId::ADD_PLAYER));

    two.session->close();
    server.tick();
    const auto after = one.take();
    CHECK(countOf(after, PacketId::PLAYER_LIST) == 1);
    CHECK(has(after, PacketId::REMOVE_ACTOR));
    CHECK(shownTexts(after) == std::vector<ShownText>{{"", "§eДругий виходить із гри"}});
}

TEST_CASE("повторний вхід з акаунта відключає стару сесію й забирає її позицію") {
    server::Server server;
    Client first{"Гравець", "7"};
    first.join(server);
    first.move({10.5f, 16.f, 8.5f});
    server.tick();
    first.take();

    Client second{"Гравець", "7"};
    second.join(server);
    CHECK(has(first.take(), PacketId::DISCONNECT));
    CHECK(first.session->isClosed());
    CHECK(second.session->spawn().x == 10.5f);
    CHECK(second.session->isInGame());
}

TEST_CASE("заповнений сервер відмовляє новому, але пускає того, хто перезаходить") {
    server::Server server;
    server.setMaxPlayers(2);
    Client first{"Перший", "1"};
    Client second{"Другий", "2"};
    first.join(server);
    second.join(server);

    Client extra{"Зайвий", "3"};
    extra.join(server);
    CHECK(extra.session->isClosed());
    const auto packets = extra.take();
    REQUIRE(packets.size() == 1);
    REQUIRE(packets[0].id == PacketId::DISCONNECT);
    CHECK(packets[0].reader().varint() == protocol::DisconnectPacket::SERVER_FULL);

    Client again{"Перший", "1"};
    again.join(server);
    CHECK(again.session->isInGame());

    second.session->close();
    server.tick();
    Client late{"Зайвий", "3"};
    late.join(server);  // місце звільнилося
    CHECK(late.session->isInGame());
}

TEST_CASE("різні акаунти й гравці без номера одне одному не заважають") {
    server::Server server;
    Client a{"A", "1"};
    Client b{"B", "2"};
    Client c{"C", ""};
    Client d{"D", ""};
    for (auto* client : {&a, &b, &c, &d}) {
        client->join(server);
    }
    for (const auto* client : {&a, &b, &c, &d}) {
        CHECK_FALSE(client->session->isClosed());
    }
}

TEST_CASE("гравець і світ переживають перезапуск сервера") {
    const auto store = std::make_shared<storage::MemoryStore>();
    store->put({{game::playerKey("42"), game::packPlayer(test::playerWithBlocks())}});
    {
        server::Server server{store};
        Client client{"Гравець", "42"};
        client.join(server);
        client.command("/gamemode survival");
        client.move({10.5f, 16.f, 8.5f}, {}, 30.f, 90.f);
        server.tick();
        client.click(12, 15, 8, 1, 7);  // скло зі слота 7
        server.tick();
        client.session->close();
        for (int i = 0; i < 100; ++i) {
            server.tick();  // світ зберігається раз на 100 тіків
        }
    }  // тут сервер чекає на фонові записи

    server::Server server{store};
    Client client{"Гравець", "42"};
    client.join(server);
    CHECK(client.session->spawn().x == 10.5f);
    CHECK(client.session->player().look().yaw == 90.f);
    CHECK_FALSE(client.session->player().isCreative());
    CHECK(client.session->player().inventory().at(7).empty());  // єдине скло вже стоїть у світі

    client.take();
    client.move({10.5f, 16.f, 8.5f});
    client.click(12, 15, 8, 1, 0);  // місце зайняте склом, тож сервер покаже його
    server.tick();
    CHECK(shownBlocks(client.take()) == std::vector<ShownBlock>{{12, 16, 8, world::blocks::GLASS.hash}});
}

TEST_CASE("клієнт може окремо спитати про список ресурсів") {
    server::Server server;
    Client client;
    client.send(PacketId::LOGIN);
    server.addSession(client.session);
    server.tick();
    client.take();
    BinaryWriter w;
    w.varuint(2);  // SEND_PACKS
    client.send(PacketId::RESOURCE_PACK_CLIENT_RESPONSE, w);
    server.tick();
    const auto packets = client.take();
    REQUIRE(packets.size() == 1);
    CHECK(packets[0].id == PacketId::RESOURCE_PACK_STACK);
}

TEST_CASE("сервер працює у своєму потоці й зупиняється") {
    server::Server server;
    Client client;
    client.send(PacketId::LOGIN);
    server.addSession(client.session);
    server.start();
    std::vector<Received> packets;
    for (int i = 0; i < 1000 && packets.empty(); ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds{10});
        packets = client.take();
    }
    server.stop();
    CHECK(has(packets, PacketId::PLAY_STATUS));
}
