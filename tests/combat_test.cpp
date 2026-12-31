#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <map>
#include <memory>
#include <string_view>
#include <vector>

#include "Client.hpp"
#include "game/PlayerData.hpp"
#include "game/World.hpp"
#include "storage/MemoryStore.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"

using namespace gc;
using namespace gc::test;

namespace {
    constexpr entity::Position FEET{8.5f, 16.f, 8.5f};

    // зомбі, що стоїть на місці
    struct Arena {
        game::World world{3};
        entt::entity zombie = entt::null;
        entt::entity player = world.addPlayer({6.5f, 16.f, 8.5f});

        Arena() {
            spawn();
        }

        void spawn(bool walks = false) {
            world.commands().push(game::SpawnMob{.position = FEET, .walks = walks});
            world.tick(0.05f);
            for (const auto e : world.registry().view<const entity::Hunts>(entt::exclude<entity::Dying>)) {
                zombie = e;
            }
        }

        void run(int ticks) {
            for (int i = 0; i < ticks; ++i) {
                world.tick(0.05f);
            }
        }

        // удар із заходу: моб летить на схід
        void hit(int damage) {
            world.commands().push(game::HurtMob{.target = zombie, .damage = damage, .from = entity::Position{6.5f, 16.f, 8.5f}, .attacker = player});
            world.tick(0.05f);
        }

        int health() const {
            return world.registry().get<entity::Health>(zombie).points;
        }
        entity::Position at() const {
            return world.registry().get<entity::Position>(zombie);
        }
    };

    // подія ActorEvent з пакета: хто й що
    std::vector<std::pair<std::uint64_t, int>> actorEvents(const std::vector<Received>& packets) {
        std::vector<std::pair<std::uint64_t, int>> found;
        for (const auto& packet : packets) {
            if (packet.id == PacketId::ACTOR_EVENT) {
                auto r = packet.reader();
                const auto id = r.varuint();
                found.emplace_back(id, r.u8());
            }
        }
        return found;
    }
}  // namespace

TEST_CASE("удар забирає здоров'я й відкидає від кривдника") {
    Arena arena;
    CHECK(arena.health() == 20);
    arena.hit(7);
    CHECK(arena.health() == 13);
    arena.run(3);
    CHECK(arena.at().y > FEET.y + 0.4f);  // підлетів
    arena.run(20);
    CHECK(arena.at().y == FEET.y);
    CHECK(arena.at().x > FEET.x + 1.5f);
    CHECK(arena.at().x < FEET.x + 3.5f);
    CHECK(std::abs(arena.at().z - FEET.z) < 0.01f);
    const auto landed = arena.at().x;
    arena.run(20);
    CHECK(arena.at().x == landed);  // далі не ковзає
}

TEST_CASE("від удару зомбі повертається обличчям до кривдника") {
    Arena arena;
    arena.hit(1);
    CHECK(std::abs(arena.world.registry().get<entity::Mob>(arena.zombie).yaw - 90.f) < 0.1f);  // 90 це захід
}

TEST_CASE("пів секунди після удару зомбі захищений") {
    Arena arena;
    arena.hit(1);
    arena.hit(1);
    CHECK(arena.health() == 19);
    arena.run(8);
    arena.hit(1);
    CHECK(arena.health() == 18);
}

TEST_CASE("відкинутий зомбі потім знову блукає") {
    Arena arena;
    arena.world.commands().push(game::Despawn{arena.zombie});
    arena.run(1);
    arena.spawn(true);
    arena.hit(1);
    arena.run(100);
    const auto before = arena.at();
    arena.run(100);
    CHECK((arena.at().x != before.x || arena.at().z != before.z));
}

TEST_CASE("під низькою стелею удар не заганяє зомбі в блок") {
    Arena arena;
    for (int x = 4; x < 14; ++x) {
        for (int z = 4; z < 13; ++z) {
            arena.world.blocks().setBlock(x, 18, z, world::blocks::STONE.hash);
        }
    }
    arena.hit(1);
    for (int i = 0; i < 20; ++i) {
        arena.run(1);
        CHECK(arena.at().y + 1.8f <= 18.f);
    }
}

TEST_CASE("загиблий зомбі падає, зникає за секунду й лишає не більше двох шматків плоті") {
    Arena arena;
    std::map<std::int16_t, int> loot;
    constexpr int KILLS = 400;
    for (int i = 0; i < KILLS; ++i) {
        arena.hit(20);
        REQUIRE(arena.world.registry().all_of<entity::Dying>(arena.zombie));
        arena.hit(20);  // мертвого вдруге не вбити
        const auto died = std::ranges::count(arena.world.mobEvents(), game::MobEvent::Kind::DIED, &game::MobEvent::kind);
        CHECK(died == 1);
        arena.world.mobEvents().clear();
        int flesh = 0;
        for (auto [e, item] : arena.world.registry().view<const entity::DroppedItem>().each()) {
            loot[item.id] += item.count;
            flesh += item.id == world::itemId("minecraft:rotten_flesh") ? item.count : 0;
            arena.world.commands().push(game::Despawn{e});
        }
        CHECK(flesh <= 2);
        arena.run(17);
        REQUIRE(arena.world.registry().valid(arena.zombie));
        arena.run(3);
        REQUIRE_FALSE(arena.world.registry().valid(arena.zombie));
        arena.spawn();
    }
    const int flesh = loot[world::itemId("minecraft:rotten_flesh")];
    CHECK(flesh > KILLS * 8 / 10);
    CHECK(flesh < KILLS * 12 / 10);
    const int rare = loot[world::itemId("minecraft:iron_ingot")] + loot[world::itemId("minecraft:carrot")] +
                     loot[world::itemId("minecraft:potato")];
    CHECK(rare >= 1);
    CHECK(rare < 30);
}

TEST_CASE("шкода від предметів така, як у Bedrock") {
    const auto damage = [](std::string_view name) { return world::items().attackDamage(world::itemId(name)); };
    CHECK(world::items().attackDamage(0) == 1);
    CHECK(damage("minecraft:stone") == 1);
    CHECK(damage("minecraft:iron_sword") == 7);
    CHECK(damage("minecraft:wooden_axe") == 4);
    CHECK(damage("minecraft:golden_pickaxe") == 3);
    CHECK(damage("minecraft:copper_shovel") == 3);
    CHECK(damage("minecraft:iron_axe") == 6);
    CHECK(damage("minecraft:diamond_hoe") == 6);
    CHECK(damage("minecraft:netherite_pickaxe") == 7);
    CHECK(damage("minecraft:netherite_axe") == 8);
    CHECK(damage("minecraft:netherite_shovel") == 6);
    CHECK(damage("minecraft:netherite_hoe") == 7);
}

TEST_CASE("клієнт отримує розмір тіла моба") {
    server::Server server;
    server.spawnMobs(400);  // один із них точно поруч зі спавном
    Client player;
    player.join(server);
    const auto packets = player.take();
    const auto it = std::ranges::find(packets, PacketId::ADD_ACTOR, &Received::id);
    REQUIRE(it != packets.end());
    auto r = it->reader();
    r.varint();
    r.varuint();
    CHECK(r.string() == "minecraft:zombie");
    r.vec3();
    r.vec3();
    for (int i = 0; i < 4; ++i) {
        r.f32();
    }
    CHECK(r.varuint() == 0);
    REQUIRE(r.varuint() == 2);
    CHECK(r.varuint() == 53);
    CHECK(r.varuint() == 3);
    CHECK(r.u8() == 3);
    CHECK(r.f32() == 0.6f);
    CHECK(r.varuint() == 54);
    CHECK(r.varuint() == 3);
    CHECK(r.u8() == 3);
    CHECK(r.f32() == 1.9f);
    CHECK(r.varuint() == 0);
    CHECK(r.varuint() == 0);
    CHECK(r.varuint() == 0);
    CHECK_FALSE(r.boolean());
    CHECK(r.remaining() == 0);
}

namespace {
    // зомбі, до якого гравець дотягується: серед багатьох береться найближчий
    struct Duel {
        std::shared_ptr<storage::MemoryStore> store = std::make_shared<storage::MemoryStore>();
        std::unique_ptr<server::Server> server;
        Client player{"Перший", "1"};
        std::uint64_t zombie = 0;
        std::map<std::uint64_t, protocol::Vec3> mobs;

        explicit Duel(game::GameMode mode = game::GameMode::SURVIVAL) {
            auto data = game::newPlayer();
            data.mode = mode;
            data.inventory.put(0, world::itemId("minecraft:iron_sword"), 1);
            data.inventory.put(1, world::itemId("minecraft:iron_pickaxe"), 1);
            store->put({{game::playerKey("1"), game::packPlayer(data)}});
            server = std::make_unique<server::Server>(store);
            server->spawnMobs(2000);
            player.join(*server);
            const auto feet = player.session->spawn();
            for (const auto& packet : player.take()) {
                if (packet.id != PacketId::ADD_ACTOR && packet.id != PacketId::MOVE_ACTOR_ABSOLUTE) {
                    continue;
                }
                auto r = packet.reader();
                if (packet.id == PacketId::ADD_ACTOR) {
                    r.varint();
                }
                const auto id = r.varuint();
                if (packet.id == PacketId::ADD_ACTOR) {
                    r.string();
                } else {
                    r.u8();
                }
                mobs[id] = r.vec3();
            }
            float nearest = 1000.f;
            for (const auto& [id, p] : mobs) {
                const float away = std::hypot(p.x - feet.x, p.y - feet.y, p.z - feet.z);
                if (away < nearest) {
                    nearest = away;
                    zombie = id;
                }
            }
            REQUIRE(nearest < 5.f);
        }

        int wear(int slot) const {
            return player.session->player().inventory().at(slot).damage;
        }

        std::vector<Received> strike() {
            player.attack(zombie);
            server->tick();
            return player.take();
        }

        void wait() {
            for (int i = 0; i < 10; ++i) {
                server->tick();
            }
            player.take();
        }
    };
}  // namespace

TEST_CASE("удар гравця: анімація, знос меча й захист") {
    Duel duel;
    using Events = std::vector<std::pair<std::uint64_t, int>>;
    CHECK(actorEvents(duel.strike()) == Events{{duel.zombie, 2}});
    CHECK(duel.wear(0) == 1);
    CHECK(actorEvents(duel.strike()).empty());  // ще захищений
    CHECK(duel.wear(0) == 1);
}

TEST_CASE("кирка від бійки зношується на 2, рукою бити можна теж") {
    Duel duel;
    duel.player.hold(1);
    CHECK(actorEvents(duel.strike()).size() == 1);
    CHECK(duel.wear(1) == 2);
    duel.player.hold(5);
    duel.wait();
    CHECK(actorEvents(duel.strike()).size() <= 1);
    CHECK(duel.wear(1) == 2);
}

TEST_CASE("у творчості меч не зношується") {
    Duel duel{game::GameMode::CREATIVE};
    CHECK(actorEvents(duel.strike()).size() == 1);
    CHECK(duel.wear(0) == 0);
}

TEST_CASE("здалеку, правою кнопкою чи по неіснуючому номеру удару немає") {
    Duel duel;
    const auto feet = duel.player.session->spawn();
    const auto remote = std::ranges::find_if(duel.mobs, [&](const auto& mob) {
        return std::hypot(mob.second.x - feet.x, mob.second.z - feet.z) > 10.f;
    });
    REQUIRE(remote != duel.mobs.end());
    duel.player.attack(remote->first);
    duel.player.attack(duel.zombie, 0);
    duel.player.attack(999'999);
    duel.player.attack(1);
    duel.server->tick();
    CHECK(actorEvents(duel.player.take()).empty());
    CHECK(duel.wear(0) == 0);
}
