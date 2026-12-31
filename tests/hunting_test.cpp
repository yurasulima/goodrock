#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "Client.hpp"
#include "game/PathFinder.hpp"
#include "game/PlayerData.hpp"
#include "game/World.hpp"
#include "storage/MemoryStore.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"

using namespace gc;
using namespace gc::test;

namespace {
    constexpr int NIGHT = 13'000;  // сонце вже не палить, а нові зомбі ще не з'являються
    constexpr int DAY = 1'000;
    constexpr auto WALL = world::blocks::STONE.hash;

    // рівний світ: підлога на 15, ноги на 16
    struct Field {
        game::World world{4};
        entt::entity zombie = entt::null;
        entt::entity player = entt::null;
        int time = NIGHT;
        int hits = 0;

        explicit Field(entity::Position playerAt, entity::Position zombieAt = {8.5f, 16.f, 8.5f}, bool walks = true) {
            player = world.addPlayer(playerAt);
            world.setPrey(player, true);
            world.commands().push(game::SpawnMob{.position = zombieAt, .walks = walks});
            world.setTime(time);
            world.tick(0.05f);
            for (const auto e : world.registry().view<const entity::Hunts>()) {
                zombie = e;
            }
        }

        void run(int ticks) {
            for (int i = 0; i < ticks; ++i) {
                world.setTime(time);
                world.tick(0.05f);
                hits += static_cast<int>(std::exchange(world.playerHits(), {}).size());
            }
        }

        // стіна поперек дороги: x, z від і до, на height блоків угору
        void wall(int x, int z0, int z1, int height, std::int32_t block = WALL) {
            for (int z = z0; z <= z1; ++z) {
                for (int y = 16; y < 16 + height; ++y) {
                    world.blocks().setBlock(x, y, z, block);
                }
            }
        }

        entity::Position at() const {
            return world.registry().get<entity::Position>(zombie);
        }
        float away() const {
            const auto a = at();
            const auto b = world.registry().get<entity::Position>(player);
            return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z);
        }
        bool hunts() const {
            return world.registry().all_of<entity::Hunting>(zombie);
        }
    };
}  // namespace

TEST_CASE("зомбі бачить гравця, підходить і б'є раз на секунду") {
    Field field{{20.5f, 16.f, 8.5f}};
    field.run(15);
    CHECK(field.hunts());
    field.run(110);
    CHECK(field.away() < 1.5f);
    field.hits = 0;
    field.run(100);
    CHECK(field.hits == 5);
    CHECK(field.away() > 0.5f);  // не залазить у гравця
}

TEST_CASE("зомбі дивиться на того, за ким женеться") {
    Field field{{20.5f, 16.f, 8.5f}};
    field.run(40);
    CHECK(std::abs(field.world.registry().get<entity::Mob>(field.zombie).yaw - 270.f) < 5.f);  // схід
}

TEST_CASE("далі 25 блоків зомбі не помічає") {
    Field field{{8.5f, 16.f, 45.5f}, {8.5f, 16.f, 8.5f}};
    field.run(11);
    CHECK_FALSE(field.hunts());
}

TEST_CASE("крізь глуху стіну не бачить, крізь скло бачить") {
    for (const auto& [block, seen] : {std::pair{WALL, false}, std::pair{world::blockHash("minecraft:glass"), true}}) {
        Field field{{14.5f, 16.f, 8.5f}, {8.5f, 16.f, 8.5f}, true};
        field.world.setPrey(field.player, false);
        field.run(15);
        field.world.commands().push(game::Despawn{field.zombie});
        field.wall(11, -20, 40, 5, block);
        field.world.commands().push(game::SpawnMob{.position = {8.5f, 16.f, 8.5f}});
        field.run(1);
        for (const auto e : field.world.registry().view<const entity::Hunts>()) {
            field.zombie = e;
        }
        field.world.setPrey(field.player, true);
        field.run(12);
        CHECK(field.hunts() == seen);
    }
}

TEST_CASE("творчість і смерть: зомбі відстає й блукає далі") {
    Field field{{16.5f, 16.f, 8.5f}};
    field.run(20);
    REQUIRE(field.hunts());
    field.world.setPrey(field.player, false);
    field.run(1);
    CHECK_FALSE(field.hunts());
    field.run(100);
    CHECK_FALSE(field.hunts());
    CHECK(field.hits == 0);
}

TEST_CASE("гравець вийшов із гри: зомбі це переживає") {
    Field field{{16.5f, 16.f, 8.5f}};
    field.run(20);
    REQUIRE(field.hunts());
    field.world.commands().push(game::Despawn{field.player});
    field.run(5);
    CHECK_FALSE(field.hunts());
}

TEST_CASE("обходить стіну з проходом збоку") {
    Field field{{18.5f, 16.f, 8.5f}};
    field.run(15);
    REQUIRE(field.hunts());
    field.wall(14, 0, 14, 3);
    field.run(400);
    CHECK(field.away() < 1.6f);
}

TEST_CASE("вилазить на сходинку в один блок і злазить з неї") {
    Field field{{20.5f, 17.f, 8.5f}};
    for (int x = 13; x <= 24; ++x) {
        field.wall(x, 0, 20, 1);
    }
    field.run(300);
    CHECK(field.at().y == 17.f);
    CHECK(field.away() < 1.5f);
    field.world.setPosition(field.player, {8.5f, 16.f, 8.5f});
    field.run(300);
    CHECK(field.at().y == 16.f);
    CHECK(field.away() < 1.5f);
}

TEST_CASE("за стіну у два блоки й паркан без проходу не потрапляє") {
    for (const auto& [block, height] : {std::pair{WALL, 2}, std::pair{world::blockHash("minecraft:oak_fence"), 1}}) {
        Field field{{18.5f, 16.f, 8.5f}};
        for (int x = 15; x <= 22; ++x) {
            field.wall(x, 5, 5, height, block);
            field.wall(x, 12, 12, height, block);
        }
        field.wall(15, 5, 12, height, block);
        field.wall(22, 5, 12, height, block);
        for (int i = 0; i < 400; ++i) {
            field.run(1);
            const auto p = field.at();
            const bool inside = p.x > 16.f && p.x < 22.f && p.z > 6.f && p.z < 12.f;
            REQUIRE_FALSE(inside);
            REQUIRE(p.y < 17.2f);
        }
    }
}

TEST_CASE("шлях: по прямій, навскоси, і якнайближче, коли дороги немає") {
    game::World world{2};
    const core::BlockPos from{0, 16, 0};
    CHECK(game::findPath(world.blocks(), from, from).empty());
    CHECK(game::findPath(world.blocks(), from, {5, 16, 0}).size() == 5);
    CHECK(game::findPath(world.blocks(), from, {5, 16, 5}).size() == 5);
    const auto up = game::findPath(world.blocks(), from, {6, 30, 0});  // у небо не дійти
    REQUIRE_FALSE(up.empty());
    CHECK(up.back() == core::BlockPos{6, 16, 0});
}

TEST_CASE("удар змушує зомбі погнатися за кривдником, навіть якщо той далеко") {
    Field field{{8.5f, 16.f, 38.5f}};
    field.run(5);
    REQUIRE_FALSE(field.hunts());
    field.world.commands().push(game::HurtMob{.target = field.zombie, .damage = 1, .from = entity::Position{8.5f, 16.f, 38.5f}, .attacker = field.player});
    field.run(1);
    CHECK(field.hunts());
}

TEST_CASE("нерухомий моб не полює й не горить") {
    Field field{{10.5f, 16.f, 8.5f}, {8.5f, 16.f, 8.5f}, false};
    field.run(50);
    CHECK_FALSE(field.hunts());
    field.time = DAY;
    field.run(500);
    CHECK(field.world.registry().get<entity::Health>(field.zombie).points == 20);
}

TEST_CASE("зграя не збивається в одну точку") {
    Field field{{20.5f, 16.f, 8.5f}};
    for (int i = 0; i < 5; ++i) {
        field.world.commands().push(game::SpawnMob{.position = {8.5f, 16.f, 8.5f}});
    }
    field.run(300);
    const auto view = field.world.registry().view<const entity::Hunts, const entity::Position>();
    for (const auto a : view) {
        const auto& p = view.get<const entity::Position>(a);
        CHECK(std::hypot(p.x - 20.5f, p.z - 8.5f) < 3.f);
        for (const auto b : view) {
            if (a != b) {
                const auto& q = view.get<const entity::Position>(b);
                CHECK(std::hypot(p.x - q.x, p.z - q.z) > 0.2f);
            }
        }
    }
}

TEST_CASE("удень зомбі надворі згоряє без рідкісного дропу, під дахом живе") {
    for (const bool roof : {false, true}) {
        Field field{{100.5f, 16.f, 100.5f}};
        field.world.setPrey(field.player, false);
        if (roof) {
            for (int x = -40; x <= 56; ++x) {
                for (int z = -40; z <= 56; ++z) {
                    field.world.blocks().setBlock(x, 20, z, WALL);
                }
            }
        }
        field.time = DAY;
        field.run(100);
        CHECK(field.world.registry().all_of<entity::Burning>(field.zombie) == !roof);
        field.run(440);
        CHECK(field.world.registry().valid(field.zombie) == roof);
    }
}

TEST_CASE("вночі зомбі не займається, а хто горів, той гасне через 8 секунд") {
    Field field{{100.5f, 16.f, 100.5f}};
    field.run(100);
    CHECK_FALSE(field.world.registry().all_of<entity::Burning>(field.zombie));
    field.time = DAY;
    field.run(25);
    REQUIRE(field.world.registry().all_of<entity::Burning>(field.zombie));
    field.time = NIGHT;
    field.run(165);
    CHECK_FALSE(field.world.registry().all_of<entity::Burning>(field.zombie));
    CHECK(field.world.registry().get<entity::Health>(field.zombie).points < 20);
    CHECK(field.world.registry().get<entity::Health>(field.zombie).points >= 10);
}

TEST_CASE("вода гасить зомбі") {
    Field field{{100.5f, 16.f, 100.5f}};
    field.time = DAY;
    field.run(25);
    REQUIRE(field.world.registry().all_of<entity::Burning>(field.zombie));
    const auto p = field.at();
    for (int dx = -2; dx <= 2; ++dx) {
        for (int dz = -2; dz <= 2; ++dz) {
            field.world.blocks().setBlock(static_cast<int>(std::floor(p.x)) + dx, 16, static_cast<int>(std::floor(p.z)) + dz,
                                          world::blockHash("minecraft:water", {{"liquid_depth", 0}}));
        }
    }
    field.run(3);
    CHECK_FALSE(field.world.registry().all_of<entity::Burning>(field.zombie));
}

namespace {
    // справжній сервер: гравець стоїть, поруч зомбі
    struct Night {
        std::shared_ptr<storage::MemoryStore> store = std::make_shared<storage::MemoryStore>();
        std::unique_ptr<server::Server> server;
        Client player{"Перший", "1"};

        explicit Night(game::GameMode mode, int health = 20) {
            auto data = game::newPlayer();
            data.mode = mode;
            data.health = health;
            store->put({{game::playerKey("1"), game::packPlayer(data)}});
            server = std::make_unique<server::Server>(store);
            server->spawnMobs(2000);
            player.join(*server);
            player.command("/time set night");
        }

        std::vector<Received> run(int ticks) {
            for (int i = 0; i < ticks; ++i) {
                player.move({8.f, 16.f, 8.f});  // точка появи висить над землею, а тут гравець уже стоїть
                server->tick();
            }
            return player.take();
        }
    };

    bool sawEvent(const std::vector<Received>& packets, std::uint64_t who, int event) {
        return std::ranges::any_of(packets, [&](const Received& packet) {
            if (packet.id != PacketId::ACTOR_EVENT) {
                return false;
            }
            auto r = packet.reader();
            return r.varuint() == who && r.u8() == event;
        });
    }
}  // namespace

TEST_CASE("зомбі б'є гравця: менше здоров'я, поштовх, а потім смерть від зомбі") {
    Night night{game::GameMode::SURVIVAL, 7};
    std::vector<Received> packets;
    for (int i = 0; i < 400 && !night.player.session->player().isDead(); ++i) {
        for (auto& packet : night.run(1)) {
            packets.push_back(std::move(packet));
        }
    }
    CHECK(sawEvent(packets, 1, 2));
    CHECK(sawEvent(packets, 1, 3));
    const auto push = std::ranges::find(packets, PacketId::SET_ACTOR_MOTION, &Received::id);
    REQUIRE(push != packets.end());
    auto r = push->reader();
    CHECK(r.varuint() == 1);
    const auto velocity = r.vec3();
    CHECK(velocity.y == 0.4f);
    CHECK(std::abs(std::hypot(velocity.x, velocity.z) - 0.4f) < 0.001f);
    CHECK(r.varuint() == 0);
    CHECK(r.remaining() == 0);
    const auto death = std::ranges::find(packets, PacketId::DEATH_INFO, &Received::id);
    REQUIRE(death != packets.end());
    auto info = death->reader();
    CHECK(info.string() == "death.attack.mob");
    CHECK(info.varuint() == 2);
    CHECK(info.string() == "Перший");
    CHECK(info.string() == "%entity.zombie.name");
    CHECK(info.remaining() == 0);
}

TEST_CASE("у творчості зомбі гравця не чіпають") {
    Night night{game::GameMode::CREATIVE};
    const auto packets = night.run(200);
    CHECK_FALSE(has(packets, PacketId::SET_ACTOR_MOTION));
    CHECK(night.player.session->player().health() == 20);
}

TEST_CASE("удень клієнт бачить, що зомбі горить") {
    Night night{game::GameMode::CREATIVE};
    night.player.command("/time set noon");
    const auto packets = night.run(40);
    const auto fire = std::ranges::find_if(packets, [](const Received& packet) {
        if (packet.id != PacketId::SET_ACTOR_DATA) {
            return false;
        }
        auto r = packet.reader();
        return r.varuint() > 1;  // не про самого гравця
    });
    REQUIRE(fire != packets.end());
    auto r = fire->reader();
    r.varuint();
    CHECK(r.varuint() == 1);
    CHECK(r.varuint() == 0);
    CHECK(r.varuint() == 7);
    CHECK(r.u8() == 7);
    CHECK(r.varint() == 1);
    CHECK(r.varuint() == 0);
    CHECK(r.varuint() == 0);
    CHECK(r.varuint() == 0);
    CHECK(r.remaining() == 0);
}
