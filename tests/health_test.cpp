#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "Client.hpp"
#include "StarterKit.hpp"
#include "game/FallDamage.hpp"
#include "game/PlayerData.hpp"
#include "storage/MemoryStore.hpp"

using namespace gc;
using namespace gc::test;

namespace {
    constexpr protocol::Vec3 GROUND{8.5f, 16.f, 8.5f};
    constexpr std::uint8_t HURT = 2;
    constexpr std::uint8_t DEATH = 3;

    std::shared_ptr<storage::MemoryStore> storeWith(game::PlayerData data) {
        auto store = std::make_shared<storage::MemoryStore>();
        store->put({{game::playerKey("1"), game::packPlayer(data)}});
        return store;
    }

    // гравець у виживанні стоїть на землі, поруч глядач у творчості
    struct Fixture {
        explicit Fixture(int health = game::MAX_HEALTH) {
            auto data = test::playerWithBlocks();
            data.mode = game::GameMode::SURVIVAL;
            data.health = health;
            store = storeWith(data);
            server = std::make_unique<server::Server>(store);
            player.join(*server);
            player.move(GROUND);
            viewer.join(*server);
            viewer.move({12.5f, 16.f, 8.5f});
            server->tick();
            server->tick();
            player.take();
            viewer.take();
        }

        // піднімає гравця на height і кладе на землю
        std::vector<Received> fall(float height) {
            player.move({GROUND.x, GROUND.y + height, GROUND.z});
            server->tick();
            player.move({GROUND.x, GROUND.y + height / 2, GROUND.z});
            server->tick();
            player.move(GROUND);
            server->tick();
            return player.take();
        }

        void pressRespawn() {
            BinaryWriter w;
            w.vec3({500.f, 500.f, 500.f});  // клієнт просить не те місце
            w.u8(2);
            w.varuint(1);
            player.send(PacketId::RESPAWN, w);
        }

        std::shared_ptr<storage::MemoryStore> store;
        std::unique_ptr<server::Server> server;
        Client player{"Перший", "1"};
        Client viewer{"Другий", "2"};
    };

    // останнє здоров'я, яке показали клієнту
    std::optional<int> shownHealth(const std::vector<Received>& packets) {
        std::optional<int> health;
        for (const auto& packet : packets) {
            if (packet.id != PacketId::UPDATE_ATTRIBUTES) {
                continue;
            }
            auto r = packet.reader();
            r.varuint();
            r.varuint();
            r.f32();
            r.f32();
            const float value = r.f32();
            r.f32();
            r.f32();
            r.f32();
            if (r.string() == "minecraft:health") {
                health = static_cast<int>(value);
            }
        }
        return health;
    }

    bool sawEvent(const std::vector<Received>& packets, std::uint8_t event) {
        return std::ranges::any_of(packets, [event](const Received& packet) {
            if (packet.id != PacketId::ACTOR_EVENT) {
                return false;
            }
            auto r = packet.reader();
            r.varuint();
            return r.u8() == event;
        });
    }

    bool emptyInventory(const server::Session& session) {
        for (int slot = 0; slot < game::Inventory::SLOTS; ++slot) {
            if (!session.player().inventory().at(slot).empty()) {
                return false;
            }
        }
        return true;
    }
}  // namespace

TEST_CASE("шкода від висоти: три блоки безкоштовно, далі по одиниці") {
    const auto damage = [](float height) {
        game::FallTracker fall;
        fall.update(height, false, false);
        fall.update(height / 2, false, false);
        return game::fallDamage(fall.update(0.f, true, false));
    };
    CHECK(damage(1.25f) == 0);  // стрибок
    CHECK(damage(3.f) == 0);
    CHECK(damage(3.25f) == 0);  // стрибок зі сходинки у два блоки
    CHECK(damage(4.f) == 1);
    CHECK(damage(10.f) == 7);
    CHECK(damage(23.f) == 20);
}

TEST_CASE("вода рятує, а сходинки не складаються в одне падіння") {
    game::FallTracker fall;
    fall.update(50.f, false, false);
    CHECK(fall.update(0.f, true, true) == 0);

    fall.update(10.f, true, false);
    for (float y = 9.f; y >= 0.f; y -= 1.f) {
        CHECK(game::fallDamage(fall.update(y, true, false)) == 0);
    }
}

TEST_CASE("падіння забирає серця, і всі бачать удар") {
    Fixture f;
    const auto packets = f.fall(10.f);
    CHECK(shownHealth(packets) == 13);
    CHECK(sawEvent(packets, HURT));
    CHECK(sawEvent(f.viewer.take(), HURT));
    CHECK_FALSE(f.player.session->player().isDead());
    CHECK(f.player.session->savedPlayer().health == 13);

    CHECK_FALSE(shownHealth(f.fall(2.f)).has_value());  // невисоко
}

TEST_CASE("приземлення посеред пачки пакетів не губиться") {
    Fixture f;
    // стрибок, приземлення і новий стрибок приходять за один тік сервера
    for (int i = 0; i < 6; ++i) {
        f.player.move({GROUND.x, GROUND.y + 2.5f, GROUND.z});
        f.player.move(GROUND);
        f.player.move({GROUND.x, GROUND.y + 0.4f, GROUND.z});
        f.server->tick();
    }
    CHECK_FALSE(shownHealth(f.player.take()).has_value());

    f.player.move({GROUND.x, GROUND.y + 10.f, GROUND.z});
    f.player.move(GROUND);
    f.player.move({GROUND.x, GROUND.y + 0.4f, GROUND.z});  // уже знову стрибнув
    f.server->tick();
    CHECK(shownHealth(f.player.take()) == 13);
}

TEST_CASE("край блока теж земля") {
    Fixture f;
    f.player.breakBlock(9, 15, 8);  // у виживанні не ламається, блок на місці
    f.player.command("/gamemode creative");
    f.server->tick();
    f.player.breakBlock(9, 15, 8);
    f.server->tick();
    f.player.command("/gamemode survival");
    f.player.move({9.28f, 26.f, 8.5f});  // тіло ширше за центр: стоїть на блоці x=8
    f.server->tick();
    f.player.take();
    f.player.move({9.28f, 16.f, 8.5f});
    f.server->tick();
    CHECK(shownHealth(f.player.take()) == 13);
}

TEST_CASE("у творчості падіння не болить, і після перемикання рахується з нуля") {
    Fixture f;
    f.player.command("/gamemode creative");
    CHECK_FALSE(shownHealth(f.fall(40.f)).has_value());

    f.player.move({GROUND.x, 56.f, GROUND.z});
    f.server->tick();
    f.player.move({GROUND.x, 18.f, GROUND.z});
    f.server->tick();
    f.player.command("/gamemode survival");
    f.player.move(GROUND);
    f.server->tick();
    CHECK_FALSE(shownHealth(f.player.take()).has_value());
}

TEST_CASE("здоров'я потроху відновлюється") {
    Fixture f{10};
    for (int i = 0; i < 80; ++i) {
        f.server->tick();
    }
    CHECK(shownHealth(f.player.take()) == 11);
}

TEST_CASE("смерть: екран, речі на землі, і мертвий нічого не робить") {
    Fixture f;
    const auto packets = f.fall(30.f);
    CHECK(f.player.session->player().isDead());
    CHECK(shownHealth(packets) == 0);
    CHECK(sawEvent(packets, DEATH));
    CHECK(has(packets, PacketId::DEATH_INFO));
    CHECK(emptyInventory(*f.player.session));

    f.server->tick();
    const auto seen = f.viewer.take();
    CHECK(sawEvent(seen, DEATH));
    CHECK(countOf(seen, PacketId::ADD_ITEM_ACTOR) == game::Inventory::HOTBAR);

    f.player.move({9.5f, 16.f, 8.5f});
    for (int i = 0; i < 25; ++i) {
        f.server->tick();
    }
    CHECK(f.player.session->position()->x == GROUND.x);
    CHECK(emptyInventory(*f.player.session));  // лежить на своїх речах, але не підбирає
    CHECK(has(f.viewer.take(), PacketId::REMOVE_ACTOR));  // тіло зникло
}

TEST_CASE("відродження: спавн, повне здоров'я, інші бачать гравця знову") {
    Fixture f;
    f.pressRespawn();  // живого це не чіпає
    f.server->tick();
    CHECK_FALSE(has(f.player.take(), PacketId::RESPAWN));

    f.fall(30.f);
    f.viewer.take();
    f.pressRespawn();
    f.server->tick();
    const auto packets = f.player.take();
    CHECK(has(packets, PacketId::RESPAWN));
    CHECK(has(packets, PacketId::MOVE_PLAYER));
    CHECK(shownHealth(packets) == game::MAX_HEALTH);
    CHECK(f.player.session->position()->y == game::SPAWN.y);

    f.server->tick();
    const auto seen = f.viewer.take();
    CHECK(has(seen, PacketId::REMOVE_ACTOR));
    CHECK(has(seen, PacketId::ADD_PLAYER));

    // приземлився зі спавну: шкоди немає
    f.player.move(GROUND);
    f.server->tick();
    CHECK_FALSE(f.player.session->player().isDead());
    CHECK(f.player.session->savedPlayer().health == game::MAX_HEALTH);
}

TEST_CASE("старі позиції після телепорту не повертають гравця назад") {
    Fixture f;
    const protocol::Vec3 away{20.5f, 16.f, 8.5f};
    f.player.move({away.x, 50.f, away.z});
    f.server->tick();
    f.player.move(away);
    f.server->tick();
    REQUIRE(f.player.session->player().isDead());

    f.pressRespawn();
    f.player.move(away);
    f.server->tick();
    f.player.move(away);
    f.server->tick();
    CHECK(f.player.session->position()->x == game::SPAWN.x);

    f.player.move({8.f, 17.f, 8.f});  // телепорт дійшов
    f.server->tick();
    f.player.move(GROUND);
    f.server->tick();
    CHECK(f.player.session->position()->x == GROUND.x);
}

TEST_CASE("під світом гравець гине, а речі зникають") {
    Fixture f;
    f.player.move({8.5f, -30.f, 8.5f});
    f.server->tick();
    for (int i = 0; i < 20; ++i) {
        f.server->tick();
    }
    f.viewer.take();
    f.player.move({8.5f, -90.f, 8.5f});
    f.server->tick();
    CHECK(f.player.session->player().isDead());
    f.server->tick();
    CHECK_FALSE(has(f.viewer.take(), PacketId::ADD_ITEM_ACTOR));
}

TEST_CASE("хто вийшов з екрана смерті, заходить живим на спавні") {
    Fixture f;
    f.fall(30.f);
    const auto saved = f.player.session->savedPlayer();
    CHECK(saved.position.x == game::SPAWN.x);
    CHECK(saved.health == game::MAX_HEALTH);
}
