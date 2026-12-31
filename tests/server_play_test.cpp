#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <cstdint>
#include <limits>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "BareHills.hpp"
#include "Client.hpp"
#include "StarterKit.hpp"
#include "game/PlayerData.hpp"
#include "storage/MemoryStore.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"

using namespace gc;
using namespace gc::test;
using world::blocks::DIRT;
using world::blocks::GLASS;
using world::blocks::GRASS;
using world::blocks::STONE;

namespace {
    constexpr protocol::Vec3 GROUND{8.5f, 16.f, 8.5f};
    constexpr int GRASS_TICKS = 18;

    // сервер з одним гравцем, який уже стоїть на землі
    struct Fixture {
        explicit Fixture(game::GameMode mode = game::GameMode::CREATIVE) : Fixture{playerIn(mode)} {}
        explicit Fixture(const game::PlayerData& data) {
            store->put({{game::playerKey("1"), game::packPlayer(data)}});
            server = std::make_unique<server::Server>(store, std::make_shared<BareHills>());
            player.join(*server);
            player.move(GROUND);
            server->tick();
            player.take();
        }

        static game::PlayerData playerIn(game::GameMode mode) {
            auto data = test::playerWithBlocks();
            data.mode = mode;
            return data;
        }

        std::vector<Received> tick(int count = 1) {
            for (int i = 0; i < count; ++i) {
                server->tick();
            }
            return player.take();
        }

        std::shared_ptr<storage::MemoryStore> store = std::make_shared<storage::MemoryStore>();
        std::unique_ptr<server::Server> server;
        Client player{"Перший", "1"};
    };
}  // namespace

TEST_CASE("чат: ім'я бере сервер, а не клієнт") {
    Fixture f;
    f.player.chat("привіт");
    CHECK(shownTexts(f.tick()) == std::vector<ShownText>{{"Перший", "привіт"}});
}

TEST_CASE("чат: сміття й спам не проходять") {
    Fixture f;
    f.player.chat("а\nб\x7f");  // керуючі символи зникають, літери лишаються
    f.player.chat("\n\t");
    f.player.chat(std::string(513, 'x'));
    CHECK(shownTexts(f.tick()) == std::vector<ShownText>{{"Перший", "аб"}});

    for (int i = 0; i < 10; ++i) {
        f.player.chat("спам");
    }
    CHECK(shownTexts(f.tick()).size() == 4);
}

TEST_CASE("команда перемикає режим, а невідома пояснює, що є") {
    Fixture f;
    f.player.command("/gamemode survival");
    const auto packets = f.tick();
    CHECK_FALSE(f.player.session->player().isCreative());
    CHECK(has(packets, PacketId::SET_PLAYER_GAME_TYPE));
    CHECK(has(packets, PacketId::UPDATE_ABILITIES));

    f.player.command("/gamemode щось");
    f.player.command("/stop");
    CHECK(shownTexts(f.tick()).size() == 2);
    CHECK_FALSE(f.player.session->player().isCreative());

    f.player.command("/gamemode 1");
    f.tick();
    CHECK(f.player.session->player().isCreative());
}

TEST_CASE("творчість: зламаний блок бачать усі") {
    Fixture f;
    Client other{"Другий", "2"};
    other.join(*f.server);
    f.tick();
    other.take();

    f.player.breakBlock(10, 15, 8);
    const std::vector<ShownBlock> expected{{10, 15, 8, world::airBlock()}};
    CHECK(shownBlocks(f.tick()) == expected);
    const auto seen = other.take();
    CHECK(shownBlocks(seen) == expected);
    CHECK(has(seen, PacketId::LEVEL_EVENT));  // частинки й звук
}

TEST_CASE("далекий блок не ламається, і клієнт отримує справжній") {
    Fixture f;
    f.player.breakBlock(30, 15, 8);
    const auto shown = shownBlocks(f.tick());
    REQUIRE(shown.size() == 1);
    CHECK(shown[0].x == 30);
    CHECK(shown[0].block != world::airBlock());
}

TEST_CASE("у виживанні миттєве ламання не працює") {
    Fixture f{game::GameMode::SURVIVAL};
    f.player.breakBlock(10, 15, 8);
    const auto shown = shownBlocks(f.tick());
    REQUIRE(shown.size() == 1);  // сервер повертає справжній блок
    CHECK(shown[0].block != world::airBlock());
}

TEST_CASE("копання: зарано не можна, вчасно можна, предмет потрапляє в інвентар") {
    Fixture f{game::GameMode::SURVIVAL};
    const auto action = [](int kind) { return BlockAction{.action = kind, .x = 9, .y = 15, .z = 8, .face = 1}; };

    f.player.move(GROUND, {action(BlockAction::START)});
    CHECK(has(f.tick(), PacketId::LEVEL_EVENT));  // тріщини
    f.player.move(GROUND, {action(BlockAction::DESTROY)});
    CHECK(shownBlocks(f.tick()) == std::vector<ShownBlock>{{9, 15, 8, GRASS.hash}});

    const int dirtBefore = f.player.session->player().inventory().at(2).count;  // земля лежить у слоті 2
    f.player.move(GROUND, {action(BlockAction::START)});
    f.tick(GRASS_TICKS);
    f.player.move(GROUND, {action(BlockAction::DESTROY)});
    CHECK(shownBlocks(f.tick()) == std::vector<ShownBlock>{{9, 15, 8, world::airBlock()}});

    // предмет лежить на дні ямки: треба зійти до нього
    f.player.move({9.5f, 15.f, 8.5f});
    CHECK(has(f.tick(40), PacketId::TAKE_ITEM_ACTOR));
    CHECK(f.player.session->player().inventory().at(2).count == dirtBefore + 1);  // із трави падає земля
}

TEST_CASE("копання: покинутий блок не можна доламати") {
    Fixture f{game::GameMode::SURVIVAL};
    const auto action = [](int kind) { return BlockAction{.action = kind, .x = 9, .y = 15, .z = 8, .face = 1}; };
    f.player.move(GROUND, {action(BlockAction::START)});
    f.tick(5);
    f.player.move(GROUND, {action(BlockAction::ABORT)});
    f.tick(GRASS_TICKS);
    f.player.move(GROUND, {action(BlockAction::DESTROY)});
    CHECK(shownBlocks(f.tick()) == std::vector<ShownBlock>{{9, 15, 8, GRASS.hash}});
}

TEST_CASE("копання: повітря, далекий блок і грань, якої не буває, нічого не починають") {
    Fixture f{game::GameMode::SURVIVAL};
    f.player.move(GROUND, {{.action = BlockAction::START, .x = 9, .y = 15, .z = 8, .face = 6}});
    CHECK_FALSE(has(f.tick(), PacketId::LEVEL_EVENT));
    f.player.move(GROUND, {{.action = BlockAction::START, .x = 9, .y = 17, .z = 8, .face = 1}});  // повітря
    CHECK_FALSE(has(f.tick(), PacketId::LEVEL_EVENT));
    f.player.move(GROUND, {{.action = BlockAction::START, .x = 30, .y = 15, .z = 8, .face = 1}});
    CHECK_FALSE(has(f.tick(), PacketId::LEVEL_EVENT));
}

TEST_CASE("блок ставиться з кожного боку сусіда") {
    // грань, по якій клацнули, і куди стане блок
    struct Side {
        int face, x, y, z;
    };
    for (const auto& side : {Side{0, 11, 17, 8}, Side{1, 11, 19, 8}, Side{2, 11, 18, 7}, Side{3, 11, 18, 9},
                             Side{4, 10, 18, 8}, Side{5, 12, 18, 8}}) {
        CAPTURE(side.face);
        Fixture f;
        for (int y = 15; y < 18; ++y) {
            f.player.click(11, y, 8, 1, 0);  // стовп із каменю до y = 18
            f.tick();
        }
        f.player.breakBlock(11, 17, 8);  // знизу верхнього блока теж має бути вільно
        f.tick();
        f.player.click(11, 18, 8, side.face, 7);
        CHECK(shownBlocks(f.tick()) == std::vector<ShownBlock>{{side.x, side.y, side.z, GLASS.hash}});
    }
}

TEST_CASE("колода, поставлена на стіну, лежить") {
    Fixture f;
    f.player.click(11, 15, 8, 1, 0);  // камінь, до якого чіплятимемо
    f.tick();
    f.player.click(11, 16, 8, 5, 5);
    CHECK(shownBlocks(f.tick()) ==
          std::vector<ShownBlock>{{12, 16, 8, world::blockHash("minecraft:oak_log", {{"pillar_axis", "x"}})}});
    f.player.click(11, 16, 8, 1, 5);
    CHECK(shownBlocks(f.tick()) == std::vector<ShownBlock>{{11, 17, 8, world::blocks::OAK_LOG.hash}});
}

TEST_CASE("клік відкриває люк, а навпочіпки з блоком у руці ставить блок поруч") {
    const auto TRAPDOOR = world::itemId("minecraft:trapdoor");
    const auto trapdoor = [](bool open) {
        return world::blockHash("minecraft:trapdoor",
                                {{"direction", 3}, {"open_bit", open}, {"upside_down_bit", false}});
    };
    auto data = test::playerWithBlocks();
    data.mode = game::GameMode::SURVIVAL;
    data.inventory.clear(0);
    data.inventory.put(0, TRAPDOOR, 5);
    data.inventory.clear(8);  // порожня рука
    Fixture f{data};

    f.player.click(11, 15, 8, 1, 0);
    CHECK(shownBlocks(f.tick()) == std::vector<ShownBlock>{{11, 16, 8, trapdoor(false)}});
    CHECK(f.player.session->player().inventory().at(0).count == 4);

    f.player.click(11, 16, 8, 1, 0);
    const auto opened = f.tick();
    CHECK(shownBlocks(opened) == std::vector<ShownBlock>{{11, 16, 8, trapdoor(true)}});
    CHECK(has(opened, PacketId::LEVEL_SOUND));
    CHECK(f.player.session->player().inventory().at(0).count == 4);  // нічого не поставили

    f.player.click(11, 16, 8, 1, 8);  // порожньою рукою теж
    CHECK(shownBlocks(f.tick()) == std::vector<ShownBlock>{{11, 16, 8, trapdoor(false)}});

    f.player.move(GROUND, {}, 0.f, 0.f, true);
    f.player.click(11, 16, 8, 1, 1);
    CHECK(shownBlocks(f.tick()) == std::vector<ShownBlock>{{11, 17, 8, world::blocks::COBBLESTONE.hash}});
    f.player.move(GROUND, {}, 0.f, 0.f, true);
    f.player.click(11, 16, 8, 1, 8);  // навпочіпки, але рука порожня
    CHECK(shownBlocks(f.tick()) == std::vector<ShownBlock>{{11, 16, 8, trapdoor(true)}});
}

namespace {
    std::int32_t door(std::string_view direction, bool right, bool open, bool upper) {
        return world::blockHash("minecraft:wooden_door", {{"door_hinge_bit", right},
                                                          {"minecraft:cardinal_direction", direction},
                                                          {"open_bit", open},
                                                          {"upper_block_bit", upper}});
    }

    // двері в першому слоті, решта як у новачка
    game::PlayerData withDoors(game::GameMode mode) {
        auto data = test::playerWithBlocks();
        data.mode = mode;
        data.inventory.clear(0);
        data.inventory.put(0, world::itemId("minecraft:wooden_door"), 5);
        return data;
    }

    // половини приходять у довільному порядку
    std::vector<ShownBlock> sorted(std::vector<ShownBlock> blocks) {
        std::ranges::sort(blocks, {}, &ShownBlock::y);
        return blocks;
    }

    int doorsIn(const Fixture& f) {
        int count = 0;
        for (int slot = 0; slot < game::Inventory::SLOTS; ++slot) {
            const auto& stack = f.player.session->player().inventory().at(slot);
            count += stack.id == world::itemId("minecraft:wooden_door") ? stack.count : 0;
        }
        return count;
    }
}  // namespace

TEST_CASE("двері: ставляться, відкриваються й ламаються обома половинами") {
    Fixture f{withDoors(game::GameMode::CREATIVE)};
    f.player.click(11, 15, 8, 1, 0);  // гравець дивиться на південь
    CHECK(sorted(shownBlocks(f.tick())) == std::vector<ShownBlock>{{11, 16, 8, door("west", false, false, false)},
                                                                   {11, 17, 8, door("west", false, false, true)}});

    f.player.click(11, 17, 8, 1, 0);  // клік по верхній відкриває обидві
    const auto opened = f.tick();
    CHECK(has(opened, PacketId::LEVEL_SOUND));
    CHECK(sorted(shownBlocks(opened)) == std::vector<ShownBlock>{{11, 16, 8, door("west", false, true, false)},
                                                                 {11, 17, 8, door("west", false, true, true)}});
    f.player.click(11, 16, 8, 1, 0);  // а по нижній закриває
    CHECK(sorted(shownBlocks(f.tick())) == std::vector<ShownBlock>{{11, 16, 8, door("west", false, false, false)},
                                                                   {11, 17, 8, door("west", false, false, true)}});

    f.player.breakBlock(11, 17, 8);
    CHECK(sorted(shownBlocks(f.tick())) ==
          std::vector<ShownBlock>{{11, 16, 8, world::airBlock()}, {11, 17, 8, world::airBlock()}});
}

TEST_CASE("другі двері поруч отримують петлі з іншого боку") {
    Fixture f{withDoors(game::GameMode::CREATIVE)};
    f.player.click(11, 15, 9, 1, 0);
    f.tick();
    // дивимось на південь, ліворуч схід: ліворуч від нових дверей уже є двері
    f.player.click(10, 15, 9, 1, 0);
    CHECK(sorted(shownBlocks(f.tick())) == std::vector<ShownBlock>{{10, 16, 9, door("west", true, false, false)},
                                                                   {10, 17, 9, door("west", true, false, true)}});
}

TEST_CASE("двері не стають на стіну й під низьку стелю") {
    Fixture f{withDoors(game::GameMode::SURVIVAL)};
    f.player.click(11, 15, 8, 1, 1);  // стовп із двох блоків
    f.player.click(11, 16, 8, 1, 2);
    f.player.click(11, 17, 8, 5, 3);  // нависає над 12, 16, 8
    f.tick();
    f.player.click(12, 15, 8, 1, 0);  // над місцем лише один вільний блок
    CHECK(shownBlocks(f.tick()) == std::vector<ShownBlock>{{12, 16, 8, world::airBlock()}, {12, 17, 8, GRASS.hash}});
    f.player.click(11, 16, 8, 3, 0);  // збоку
    CHECK(shownBlocks(f.tick()) ==
          std::vector<ShownBlock>{{11, 16, 9, world::airBlock()}, {11, 17, 9, world::airBlock()}});
    CHECK(f.player.session->player().inventory().at(0).count == 5);
}

TEST_CASE("двері без підлоги випадають одним предметом") {
    Fixture f{withDoors(game::GameMode::SURVIVAL)};
    f.player.click(9, 15, 8, 1, 0);
    f.tick();
    CHECK(doorsIn(f) == 4);
    f.player.move(GROUND, {{.action = BlockAction::START, .x = 9, .y = 15, .z = 8, .face = 1}});
    f.tick(GRASS_TICKS);
    f.player.move(GROUND, {{.action = BlockAction::DESTROY, .x = 9, .y = 15, .z = 8, .face = 1}});
    const auto shown = sorted(shownBlocks(f.tick()));
    CHECK(shown == std::vector<ShownBlock>{{9, 15, 8, world::airBlock()},
                                           {9, 16, 8, world::airBlock()},
                                           {9, 17, 8, world::airBlock()}});
    f.player.move({9.5f, 15.f, 8.5f});  // предмет упав у ямку
    f.tick(40);
    CHECK(doorsIn(f) == 5);
}

TEST_CASE("блок не ставиться в гравця, в зайняте місце і в повітрі") {
    Fixture f;
    f.player.click(8, 15, 8, 1, 0);  // під ноги самому собі
    CHECK(shownBlocks(f.tick()) == std::vector<ShownBlock>{{8, 16, 8, world::airBlock()}});
    f.player.click(11, 14, 8, 1, 0);  // там уже трава
    CHECK(shownBlocks(f.tick()) == std::vector<ShownBlock>{{11, 15, 8, GRASS.hash}});
    f.player.click(11, 18, 8, 1, 0);  // немає до чого чіпляти
    CHECK(shownBlocks(f.tick()) == std::vector<ShownBlock>{{11, 19, 8, world::airBlock()}});
}

TEST_CASE("клац із неможливим слотом або гранню сервер пропускає") {
    Fixture f;
    f.player.click(11, 15, 8, 1, 9);
    f.player.click(11, 15, 8, 1, -1);
    f.player.click(11, 15, 8, 6, 0);
    f.player.click(40, 15, 8, 1, 0);
    CHECK(shownBlocks(f.tick()).empty());
}

TEST_CASE("поставлений блок витрачається лише у виживанні") {
    Fixture creative;
    creative.player.click(11, 15, 8, 1, 0);
    CHECK(shownBlocks(creative.tick()) == std::vector<ShownBlock>{{11, 16, 8, STONE.hash}});
    CHECK(creative.player.session->player().inventory().at(0).count == 1);

    Fixture survival{game::GameMode::SURVIVAL};
    survival.player.click(11, 15, 8, 1, 0);
    const auto packets = survival.tick();
    CHECK(shownBlocks(packets) == std::vector<ShownBlock>{{11, 16, 8, STONE.hash}});
    CHECK(has(packets, PacketId::INVENTORY_CONTENT));
    CHECK(survival.player.session->player().inventory().at(0).empty());
}

TEST_CASE("телепорт клієнта сервер скасовує, але не засипає його пакетами") {
    Fixture f;
    f.player.move({500.f, 16.f, 8.5f});
    CHECK(countOf(f.tick(), PacketId::MOVE_PLAYER) == 1);
    CHECK(f.player.session->position()->x == GROUND.x);

    f.player.move({500.f, 16.f, 8.5f});
    CHECK_FALSE(has(f.tick(), PacketId::MOVE_PLAYER));  // щойно повертали
    f.tick(20);
    f.player.move({500.f, 16.f, 8.5f});
    CHECK(has(f.tick(), PacketId::MOVE_PLAYER));
}

TEST_CASE("позиція з NaN не потрапляє на сервер") {
    Fixture f;
    f.player.move({std::numeric_limits<float>::quiet_NaN(), 16.f, 8.5f});
    f.tick();
    CHECK(f.player.session->position()->x == GROUND.x);
}

TEST_CASE("гравець пішов у сусідній чанк і отримав нові") {
    Fixture f;
    f.player.move({24.5f, 16.f, 8.5f});
    std::vector<std::int64_t> columns;
    for (int i = 0; i < 2000 && columns.size() < 9; ++i) {
        for (const auto& packet : f.tick()) {
            if (packet.id == PacketId::LEVEL_CHUNK) {
                columns.push_back(packet.reader().varint());
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
    }
    // клієнт має коло, тож у кожному ряду з'являється по одному чанку з нового боку
    std::ranges::sort(columns);
    CHECK(columns == std::vector<std::int64_t>{1, 1, 3, 3, 4, 4, 4, 4, 5});
}

TEST_CASE("викинутий клавішею предмет бачить сусід") {
    Fixture f;
    Client other{"Другий", "2"};
    other.join(*f.server);
    other.take();

    f.player.drop(0, 1, 1);
    CHECK(has(f.tick(2), PacketId::INVENTORY_CONTENT));
    CHECK(f.player.session->player().inventory().at(0).empty());
    CHECK(has(other.take(), PacketId::ADD_ITEM_ACTOR));
}

TEST_CASE("інвентар відкривається один раз, поки його не закрили") {
    Fixture f;
    BinaryWriter open;
    open.u8(6);
    BinaryWriter close;
    close.u8(0);
    close.u8(0xff);
    close.boolean(false);

    f.player.send(PacketId::INTERACT, open);
    f.player.send(PacketId::INTERACT, open);
    CHECK(countOf(f.tick(), PacketId::CONTAINER_OPEN) == 1);
    f.player.send(PacketId::CONTAINER_CLOSE, close);
    f.player.send(PacketId::INTERACT, open);
    const auto packets = f.tick();
    CHECK(countOf(packets, PacketId::CONTAINER_CLOSE) == 1);
    CHECK(countOf(packets, PacketId::CONTAINER_OPEN) == 1);
}

TEST_CASE("копання припиняється, коли гравець відійшов") {
    Fixture f{game::GameMode::SURVIVAL};
    f.player.move(GROUND, {{.action = BlockAction::START, .x = 9, .y = 15, .z = 8, .face = 1}});
    f.tick();
    for (float x = 8.5f; x > -4.f; x -= 0.5f) {
        f.player.move({x, 16.f, 8.5f});
        f.tick();
    }
    f.player.move({-4.f, 16.f, 8.5f});
    CHECK_FALSE(has(f.tick(20), PacketId::LEVEL_EVENT));  // частинок від копання вже немає
}

TEST_CASE("зміни блоків не йдуть гравцеві, який далеко") {
    Fixture f;
    auto data = test::playerWithBlocks();
    data.position.x = 500.f;
    f.store->put({{game::playerKey("2"), game::packPlayer(data)}});
    Client distant{"Далекий", "2"};
    distant.join(*f.server);
    CHECK(distant.session->spawn().x == 500.f);
    f.tick();
    distant.take();

    f.player.breakBlock(10, 15, 8);
    CHECK(shownBlocks(f.tick()).size() == 1);
    const auto packets = distant.take();
    CHECK(shownBlocks(packets).empty());
    CHECK_FALSE(has(packets, PacketId::LEVEL_EVENT));
}

TEST_CASE("у повний інвентар предмет підбирається частково, решта лежить") {
    auto full = test::playerWithBlocks();
    for (int slot = 0; slot < game::Inventory::SLOTS; ++slot) {
        full.inventory.put(slot, 1, slot == 5 ? 62 : 64);
    }
    auto rich = test::playerWithBlocks();
    rich.inventory.put(0, 1, 5);
    Fixture f;
    f.store->put({{game::playerKey("2"), game::packPlayer(full)}, {game::playerKey("3"), game::packPlayer(rich)}});
    Client taker{"Повний", "2"};
    Client giver{"Щедрий", "3"};
    taker.join(*f.server);
    giver.join(*f.server);

    f.player.move({4.5f, 16.f, 8.5f});  // щоб не забрав сам
    giver.move(GROUND, {}, 90.f);       // дивиться під ноги
    taker.move(GROUND);
    f.tick();
    giver.drop(0, 1, 5);
    f.tick();
    giver.move({12.5f, 16.f, 8.5f});
    f.tick(60);
    CHECK(taker.session->player().inventory().at(5).count == 64);

    taker.move({4.5f, 16.f, 8.5f});
    giver.move({9.5f, 16.f, 8.5f});
    f.tick(5);
    CHECK(giver.session->player().inventory().at(0).count == 3);  // решту забрав назад
}

TEST_CASE("у творчості копання з PlayerAuthInput не враховується") {
    Fixture f;
    f.player.move(GROUND, {{.action = BlockAction::START, .x = 9, .y = 15, .z = 8, .face = 1}});
    CHECK_FALSE(has(f.tick(), PacketId::LEVEL_EVENT));
}

TEST_CASE("предмет із курсора повертається, коли інвентар закрили") {
    auto data = test::playerWithBlocks();
    data.inventory.put(game::Inventory::CURSOR, data.inventory.at(2).id, 5);  // такий самий предмет уже є в слоті 2
    Fixture f;
    f.player.session->setPlayer(data);
    BinaryWriter close;
    close.u8(0);
    close.u8(0xff);
    close.boolean(false);
    f.player.send(PacketId::CONTAINER_CLOSE, close);
    CHECK(has(f.tick(), PacketId::INVENTORY_CONTENT));
    CHECK(f.player.session->player().inventory().at(game::Inventory::CURSOR).empty());
    CHECK(f.player.session->player().inventory().at(2).count == 6);
}

TEST_CASE("предмет із курсора не зникає, коли інвентар повний") {
    auto data = test::playerWithBlocks();
    data.mode = game::GameMode::SURVIVAL;
    for (int slot = 0; slot < game::Inventory::SLOTS; ++slot) {
        data.inventory.put(slot, 1, 64);
    }
    data.inventory.put(game::Inventory::CURSOR, 2, 10);
    Fixture f;
    Client watcher{"Свідок", "2"};
    watcher.join(*f.server);
    watcher.take();
    f.player.session->setPlayer(data);

    SECTION("гравець закрив інвентар") {
        BinaryWriter close;
        close.u8(0);
        close.u8(0xff);
        close.boolean(false);
        f.player.send(PacketId::CONTAINER_CLOSE, close);
    }
    SECTION("гравець вийшов із гри") {
        f.player.session->close();
    }
    f.tick(2);
    CHECK(f.player.session->player().inventory().at(game::Inventory::CURSOR).empty());
    CHECK(countOf(watcher.take(), PacketId::ADD_ITEM_ACTOR) == 1);  // лежить на землі
}

TEST_CASE("кайло в руці: камінь копається швидко, і з нього падає кругляк") {
    auto data = Fixture::playerIn(game::GameMode::SURVIVAL);
    data.inventory.put(1, world::itemId("minecraft:iron_pickaxe"), 1);  // камінь лежить у слоті 0
    Fixture f{data};
    f.player.click(9, 15, 8, 1, 0);
    f.tick();
    const auto dig = [&](int ticks) {
        const auto action = [](int kind) { return BlockAction{.action = kind, .x = 9, .y = 16, .z = 8, .face = 1}; };
        f.player.move(GROUND, {action(BlockAction::START)});
        f.tick(ticks);
        f.player.move(GROUND, {action(BlockAction::DESTROY)});
        return shownBlocks(f.tick());
    };

    // рукою за 8 тіків не встигнути
    f.player.hold(3);
    CHECK(dig(8) == std::vector<ShownBlock>{{9, 16, 8, STONE.hash}});

    // слот лівої руки й слот, якого немає, нічого не міняють
    f.player.hold(1, 119);
    f.player.hold(9);
    CHECK(dig(8) == std::vector<ShownBlock>{{9, 16, 8, STONE.hash}});

    f.player.hold(1);
    CHECK(dig(8) == std::vector<ShownBlock>{{9, 16, 8, world::airBlock()}});

    f.player.move({9.5f, 16.f, 8.5f});
    CHECK(has(f.tick(40), PacketId::TAKE_ITEM_ACTOR));
    int cobblestone = 0;
    for (int slot = 0; slot < game::Inventory::SLOTS; ++slot) {
        const auto& stack = f.player.session->player().inventory().at(slot);
        cobblestone += stack.id == world::itemId("minecraft:cobblestone") ? stack.count : 0;
    }
    CHECK(cobblestone == 1);  // стартовий кругляк замінило кайло
}

TEST_CASE("кайло зношується, не лікується від викидання й нарешті ламається") {
    const auto PICKAXE = world::itemId("minecraft:iron_pickaxe");
    auto data = Fixture::playerIn(game::GameMode::SURVIVAL);
    data.inventory.put(0, PICKAXE, 1, 247);
    Fixture f{data};
    const auto held = [&] { return f.player.session->player().inventory().at(0); };
    const auto dig = [&](int x) {
        const auto action = [x](int kind) { return BlockAction{.action = kind, .x = x, .y = 15, .z = 8, .face = 1}; };
        f.player.move(GROUND, {action(BlockAction::START)});
        f.tick(GRASS_TICKS);
        f.player.move(GROUND, {action(BlockAction::DESTROY)});
        return f.tick();
    };

    CHECK(has(dig(10), PacketId::INVENTORY_CONTENT));
    CHECK(held().damage == 248);

    f.player.drop(0, PICKAXE, 1);
    f.tick();
    CHECK(held().empty());
    // політав і впав попереду, йдемо по нього
    for (int step = 0; step < 60 && held().empty(); ++step) {
        f.player.move({8.5f, 16.f, 8.5f + 0.1f * static_cast<float>(step)});
        f.tick(2);
    }
    REQUIRE(held().id == PICKAXE);
    CHECK(held().damage == 248);

    f.player.move(GROUND);
    f.tick(20);
    dig(11);
    CHECK(held().damage == 249);
    dig(9);
    CHECK(held().empty());
}

TEST_CASE("сокира обтісує колоду, не повертаючи її, і зношується") {
    auto data = Fixture::playerIn(game::GameMode::SURVIVAL);
    data.inventory.put(0, world::itemId("minecraft:oak_log"), 5);
    data.inventory.put(1, world::itemId("minecraft:iron_axe"), 1);
    Fixture f{data};
    const auto log = [](std::string_view name) { return world::blockHash(name, {{"pillar_axis", "x"}}); };
    f.player.click(10, 15, 8, 1, 0);  // опора
    f.tick();
    f.player.click(10, 16, 8, 5, 0);  // лежача колода збоку
    f.tick();

    f.player.click(11, 16, 8, 1, 0);  // у руці колода: ставить ще одну
    CHECK(shownBlocks(f.tick()).at(0).y == 17);

    f.player.hold(1);
    f.player.click(11, 16, 8, 1, 1);
    const auto packets = f.tick();
    CHECK(shownBlocks(packets) == std::vector<ShownBlock>{{11, 16, 8, log("minecraft:stripped_oak_log")}});
    CHECK(has(packets, PacketId::LEVEL_SOUND));
    CHECK(f.player.session->player().inventory().at(1).damage == 1);

    f.player.click(11, 16, 8, 1, 1);  // удруге вже нема чого
    CHECK(shownBlocks(f.tick()).empty());
    CHECK(f.player.session->player().inventory().at(1).damage == 1);
}

TEST_CASE("лопата робить стежку, якщо зверху вільно") {
    auto data = Fixture::playerIn(game::GameMode::SURVIVAL);
    data.inventory.put(0, world::itemId("minecraft:stone"), 5);
    data.inventory.put(1, world::itemId("minecraft:iron_shovel"), 1);
    Fixture f{data};
    const auto path = world::blockHash("minecraft:grass_path", {});

    f.player.click(10, 15, 8, 1, 0);  // камінь на траву
    f.tick();
    f.player.hold(1);
    f.player.click(10, 15, 8, 5, 1);  // під каменем не можна
    f.player.click(11, 15, 8, 0, 1);  // знизу теж
    CHECK(shownBlocks(f.tick()).empty());

    f.player.click(11, 15, 8, 1, 1);
    const auto packets = f.tick();
    CHECK(shownBlocks(packets) == std::vector<ShownBlock>{{11, 15, 8, path}});
    CHECK(has(packets, PacketId::LEVEL_SOUND));
    CHECK(f.player.session->player().inventory().at(1).damage == 1);

    f.player.click(11, 15, 8, 1, 1);  // стежка вже є
    CHECK(shownBlocks(f.tick()).empty());
    CHECK(f.player.session->player().inventory().at(1).damage == 1);
}

TEST_CASE("мотика робить грядку, якщо зверху вільно") {
    auto data = Fixture::playerIn(game::GameMode::SURVIVAL);
    data.inventory.put(0, world::itemId("minecraft:stone"), 5);
    data.inventory.put(1, world::itemId("minecraft:iron_hoe"), 1);
    data.inventory.put(2, world::itemId("minecraft:iron_shovel"), 1);
    data.inventory.put(3, world::itemId("minecraft:coarse_dirt"), 1);
    Fixture f{data};
    const auto farmland = world::blockHash("minecraft:farmland", {{"moisturized_amount", 0}});

    f.player.click(10, 15, 8, 1, 0);  // камінь на траву
    f.tick();
    f.player.hold(1);
    f.player.click(10, 15, 8, 5, 1);  // під каменем не можна
    f.player.click(11, 15, 8, 0, 1);  // знизу теж
    f.player.click(10, 16, 8, 1, 1);  // камінь не орють
    CHECK(shownBlocks(f.tick()).empty());

    f.player.click(11, 15, 8, 1, 1);
    const auto packets = f.tick();
    CHECK(shownBlocks(packets) == std::vector<ShownBlock>{{11, 15, 8, farmland}});
    CHECK(has(packets, PacketId::LEVEL_SOUND));
    CHECK(f.player.session->player().inventory().at(1).damage == 1);

    f.player.click(11, 15, 8, 1, 1);  // грядка вже є
    CHECK(shownBlocks(f.tick()).empty());
    CHECK(f.player.session->player().inventory().at(1).damage == 1);

    f.player.hold(2);
    f.player.click(12, 15, 8, 1, 2);  // стежка лопатою
    f.tick();
    f.player.hold(1);
    f.player.click(12, 15, 8, 1, 1);  // стежка теж стає грядкою
    CHECK(shownBlocks(f.tick()) == std::vector<ShownBlock>{{12, 15, 8, farmland}});

    f.player.hold(3);
    f.player.click(9, 15, 8, 1, 3);  // груба земля на траву
    f.tick();
    f.player.hold(1);
    f.player.click(9, 16, 8, 1, 1);  // груба земля спершу стає звичайною
    CHECK(shownBlocks(f.tick()) == std::vector<ShownBlock>{{9, 16, 8, world::blocks::DIRT.hash}});
}
