#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

#include "BareHills.hpp"
#include "Client.hpp"
#include "game/Hunger.hpp"
#include "game/PlayerData.hpp"
#include "protocol/packets/ItemRegistryPacket.hpp"
#include "storage/MemoryStore.hpp"
#include "world/item/Items.hpp"

using namespace gc;
using namespace gc::test;

namespace {
    constexpr protocol::Vec3 GROUND{8.5f, 16.f, 8.5f};

    // яку шкалу голоду сервер показав останньою
    std::optional<int> shownFood(const std::vector<Received>& packets) {
        std::optional<int> food;
        for (const auto& packet : packets) {
            if (packet.id != PacketId::UPDATE_ATTRIBUTES) {
                continue;
            }
            auto r = packet.reader();
            r.varuint();
            for (auto left = r.varuint(); left > 0; --left) {
                r.f32();
                r.f32();
                const float value = r.f32();
                r.f32();
                r.f32();
                r.f32();
                if (r.string() == "minecraft:player.hunger") {
                    food = static_cast<int>(value);
                }
                r.varuint();
            }
        }
        return food;
    }

    struct Fixture {
        explicit Fixture(game::Hunger hunger, int health = game::MAX_HEALTH,
                         game::GameMode mode = game::GameMode::SURVIVAL) {
            auto data = game::newPlayer();
            data.mode = mode;
            data.health = health;
            data.hunger = hunger;
            data.inventory.put(0, world::itemId("minecraft:bread"), 3);
            store->put({{game::playerKey("1"), game::packPlayer(data)}});
            server = std::make_unique<server::Server>(store, std::make_shared<BareHills>());
            player.join(*server);
            player.move(GROUND);
            server->tick();
            shownAtJoin = shownFood(player.take());
        }
        std::vector<Received> tick(int count = 1) {
            for (int i = 0; i < count; ++i) {
                server->tick();
            }
            return player.take();
        }
        // клац у повітря: почав їсти або доїв
        void use() {
            BinaryWriter w;
            w.varint(0);
            w.boolean(false);
            w.varuint(2);
            w.varuint(0);
            w.varint(1);
            w.u8(1);
            w.blockPos(0, 0, 0);
            w.u8(255);
            w.varint(0);
            w.u8(0);
            emptyItem(w);
            w.vec3({});
            w.vec3({});
            player.send(PacketId::INVENTORY_TRANSACTION, w);
        }
        void release() {
            BinaryWriter w;
            w.varint(0);
            w.boolean(false);
            w.varuint(4);
            w.varuint(0);
            w.varint(0);
            w.varint(0);
            emptyItem(w);
            w.vec3({});
            w.u8(0);
            player.send(PacketId::INVENTORY_TRANSACTION, w);
        }
        // пакет руху з прапорцями: 20 біжить, 31 стрибнув
        void moveWith(protocol::Vec3 feet, const std::vector<int>& flags) {
            BinaryWriter w;
            w.f32(0.f);
            w.f32(0.f);
            w.vec3({feet.x, feet.y + protocol::EYE_HEIGHT, feet.z});
            w.f32(0.f);
            w.f32(0.f);
            w.f32(0.f);
            w.varuint(flags.size());
            for (const int flag : flags) {
                w.varint(flag);
            }
            w.varuint(1);
            w.varuint(0);
            w.varint(2);
            w.f32(0.f);
            w.f32(0.f);
            w.varuint(0);
            w.vec3({});
            w.boolean(false);
            w.boolean(false);
            w.boolean(false);
            player.send(PacketId::PLAYER_AUTH_INPUT, w);
        }
        int bread() const {
            return player.session->player().inventory().at(0).count;
        }
        const game::Hunger& hunger() const {
            return player.session->player().hunger();
        }

        std::optional<int> shownAtJoin;
        std::shared_ptr<storage::MemoryStore> store = std::make_shared<storage::MemoryStore>();
        std::unique_ptr<server::Server> server;
        Client player{"Перший", "1"};

    private:
        static void emptyItem(BinaryWriter& w) {
            w.le(std::uint16_t{0});
            w.le(std::uint16_t{0});
            w.varuint(0);
            w.boolean(false);
            w.varuint(0);
            w.string("");
        }
    };
}  // namespace

TEST_CASE("утома з'їдає спершу запас, потім шкалу") {
    game::Hunger hunger{.food = 20, .saturation = 1.f};
    hunger.tire(3.9f);
    CHECK(hunger.saturation == 1.f);
    hunger.tire(0.2f);
    CHECK(hunger.saturation == 0.f);
    CHECK(hunger.food == 20);
    hunger.tire(8.f);
    CHECK(hunger.food == 18);
    hunger.tire(1000.f);
    CHECK(hunger.food == 0);
}

TEST_CASE("хліб втамовує голод, а запас не більший за шкалу") {
    const auto* bread = world::items().foodOf(world::itemId("minecraft:bread"));
    REQUIRE(bread);
    game::Hunger hunger{.food = 6, .saturation = 0.f};
    hunger.eat(*bread);
    CHECK(hunger.food == 11);
    CHECK(hunger.saturation == Catch::Approx(6.f));
    hunger.eat(*bread);
    hunger.eat(*bread);
    CHECK(hunger.food == 20);
    CHECK(hunger.saturation == Catch::Approx(18.f));
    hunger.eat(*bread);
    CHECK(hunger.saturation == Catch::Approx(20.f));
}

TEST_CASE("хліб з'їдається за 32 тіки, а зарано ні") {
    Fixture f{{.food = 5, .saturation = 0.f}};
    f.use();
    f.tick(10);
    f.use();
    f.tick();
    CHECK(f.bread() == 3);
    f.tick(21);
    f.use();
    CHECK(shownFood(f.tick()) == 10);
    CHECK(f.bread() == 2);
    f.tick(31);
    f.use();  // тримав кнопку далі
    CHECK(shownFood(f.tick()) == 15);
    CHECK(f.bread() == 1);
}

TEST_CASE("не доїв: відпустив кнопку, узяв інше або зник надовго") {
    Fixture f{{.food = 5, .saturation = 0.f}};
    f.use();
    f.tick(20);
    f.release();
    f.tick(12);
    f.use();  // це вже новий початок
    f.tick();
    CHECK(f.bread() == 3);

    f.player.hold(1);
    f.tick();
    f.player.hold(0);
    f.tick(31);
    f.use();
    f.tick();
    CHECK(f.bread() == 3);

    f.tick(200);
    f.use();
    f.tick();
    CHECK(f.bread() == 3);
    CHECK(f.hunger().food == 5);
}

TEST_CASE("ситий і творець не їдять") {
    Fixture full{{}};
    full.use();
    full.tick(32);
    full.use();
    full.tick();
    CHECK(full.bread() == 3);

    Fixture creative{{.food = 5}, game::MAX_HEALTH, game::GameMode::CREATIVE};
    creative.use();
    creative.tick(32);
    creative.use();
    creative.tick();
    CHECK(creative.bread() == 3);
}

TEST_CASE("біг і стрибки втомлюють, хода ні") {
    Fixture f{{.food = 20, .saturation = 0.f}};
    for (int i = 1; i <= 10; ++i) {
        f.moveWith({8.5f + 0.2f * static_cast<float>(i), 16.f, 8.5f}, {});
        f.tick();
    }
    CHECK(f.hunger().exhaustion == 0.f);
    f.moveWith({10.5f, 16.f, 8.5f}, {20});
    f.tick();
    for (int i = 1; i <= 10; ++i) {
        f.moveWith({10.5f - 0.2f * static_cast<float>(i), 16.f, 8.5f}, {20});
        f.tick();
    }
    CHECK(f.hunger().exhaustion == Catch::Approx(0.2f).margin(0.001));  // два блоки бігом
    f.moveWith({8.5f, 16.f, 8.5f}, {31});
    f.tick();
    CHECK(f.hunger().exhaustion == Catch::Approx(0.25f).margin(0.001));
    f.moveWith({8.5f, 16.f, 8.5f}, {20, 31});
    f.tick();
    CHECK(f.hunger().exhaustion == Catch::Approx(0.45f).margin(0.001));
}

TEST_CASE("здоров'я повертається лише в ситого, і це коштує їжі") {
    Fixture fed{{.food = 18, .saturation = 0.f}, 10};
    fed.tick(80);
    CHECK(fed.player.session->player().health() == 11);
    CHECK(fed.hunger().food == 17);  // шість утоми: мінус одиниця, два лишилося
    fed.tick(160);
    CHECK(fed.player.session->player().health() == 11);  // уже не ситий

    Fixture starving{{.food = 0, .saturation = 0.f}, 3};
    starving.tick(80);
    CHECK(starving.player.session->player().health() == 2);
    starving.tick(320);
    CHECK(starving.player.session->player().health() == 1);  // але не помирає
}

TEST_CASE("голод зберігається, показується при вході й зникає після смерті") {
    auto player = game::newPlayer();
    player.hunger = {.food = 7, .saturation = 2.5f};
    const auto copy = game::unpackPlayer(game::packPlayer(player));
    CHECK(copy.hunger.food == 7);
    CHECK(copy.hunger.saturation == 2.5f);

    Fixture f{{.food = 7, .saturation = 2.5f}};
    CHECK(f.shownAtJoin == 7);
    CHECK(f.player.session->player().hunger().food == 7);
    CHECK(f.player.session->savedPlayer().hunger.food == 7);
    f.player.session->respawn(GROUND);
    CHECK(shownFood(f.tick()) == 20);
}

TEST_CASE("клієнт отримує ванільний опис хліба") {
    protocol::BinaryWriter w;
    protocol::ItemRegistryPacket{{{.name = "a", .id = 5, .nutrition = 5, .saturation = 0.6f}}}.write(w);
    using namespace std::string_view_literals;
    constexpr auto EXPECTED =
            "\001\001a\005\000\000\000"
            "\012\000\012\012components\012\016minecraft:food\001\016can_always_eat\000\003\015cooldown_time"
            "\000\010\015cooldown_type\000\003\011nutrition\012\003\015on_use_action\001\011\014on_use_range"
            "\005\006\000\000\000A\000\000\000A\000\000\000A\005\023saturation_modifier\232\231\031\077\010"
            "\021using_converts_to\000\000\003\026minecraft:use_duration@\000\000"sv;
    CHECK(std::string_view{reinterpret_cast<const char*>(w.data().data()), w.data().size()} == EXPECTED);
}
