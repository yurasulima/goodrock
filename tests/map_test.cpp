#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <goodrock/Mod.hpp>
#include <memory>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "BareHills.hpp"
#include "Client.hpp"
#include "game/MapPainter.hpp"
#include "game/Maps.hpp"
#include "game/PlayerData.hpp"
#include "mod/LoadedMod.hpp"
#include "mod/Picture.hpp"
#include "protocol/ItemStack.hpp"
#include "server/MapStore.hpp"
#include "storage/MemoryStore.hpp"
#include "world/BlockEntity.hpp"
#include "world/ChunkCodec.hpp"
#include "world/block/Blocks.hpp"
#include "world/block/MapColors.hpp"
#include "world/item/Items.hpp"

using namespace gc;
using namespace gc::test;

namespace {
    using Enable = std::function<void(goodrock::Server&)>;

    class MapMod final : public goodrock::Mod {
    public:
        explicit MapMod(Enable enable) : enable_{std::move(enable)} {}
        void onEnable(goodrock::Server& server) override {
            enable_(server);
        }

    private:
        Enable enable_;
    };

    void addMod(server::Server& server, Enable enable) {
        server.addMod({.name = "test",
                       .library = nullptr,
                       .mod = {new MapMod{std::move(enable)}, [](goodrock::Mod* old) { delete old; }}});
    }

    std::vector<goodrock::Color> filled(goodrock::Color color) {
        return std::vector<goodrock::Color>(goodrock::MAP_SIZE * goodrock::MAP_SIZE, color);
    }

    void giveOnCommand(goodrock::Server& server) {
        server.addCommand("give", [](goodrock::Player& player, std::string_view name) {
            if (!player.giveMap(name)) {
                player.send("ні");
            }
        });
    }

    struct ShownMap {
        std::int64_t id = 0;
        std::vector<std::uint8_t> pixels;
        int width = 0, height = 0, x = 0, y = 0;
    };

    std::vector<ShownMap> shownMaps(const std::vector<Received>& packets) {
        std::vector<ShownMap> result;
        for (const auto& packet : packets) {
            if (packet.id != PacketId::CLIENTBOUND_MAP_ITEM_DATA) {
                continue;
            }
            auto r = packet.reader();
            ShownMap map{.id = r.varint(), .pixels = {}};
            r.u8();  // вимір
            CHECK(r.boolean());
            r.varint();
            r.varint();
            r.varint();
            CHECK(r.boolean());
            CHECK(r.varuint() == 1);
            CHECK(r.varint() == map.id);
            CHECK(r.boolean());
            r.u8();  // масштаб
            CHECK_FALSE(r.boolean());
            CHECK_FALSE(r.boolean());
            for (int* value : {&map.width, &map.height, &map.x, &map.y}) {
                CHECK(r.boolean());
                *value = static_cast<int>(r.varint());
            }
            CHECK(r.boolean());
            const auto count = static_cast<std::size_t>(map.width * map.height);
            CHECK(r.varuint() == count);
            const auto pixels = r.bytes(count * 4);
            map.pixels = {pixels.begin(), pixels.end()};
            CHECK(r.remaining() == 0);
            result.push_back(std::move(map));
        }
        return result;
    }

    void askMap(Client& client, std::int64_t id) {
        BinaryWriter w;
        w.varint(id);
        w.le(std::uint32_t{0});
        client.send(PacketId::MAP_INFO_REQUEST, w);
    }

    // права кнопка в повітрі
    void useInAir(Client& client, bool repeated = false) {
        BinaryWriter w;
        w.varint(0);
        w.boolean(false);
        w.varuint(2);
        w.varuint(0);
        w.varint(1);  // не по блоку
        w.u8(repeated ? 2 : 1);
        w.blockPos(0, 0, 0);
        w.u8(255);
        w.varint(0);
        w.u8(0);
        w.le(std::uint16_t{0});
        w.le(std::uint16_t{0});
        w.varuint(0);
        w.boolean(false);
        w.varuint(0);
        w.string("");
        w.vec3({});
        w.vec3({});
        client.send(PacketId::INVENTORY_TRANSACTION, w);
    }

    const world::ItemStack& firstSlot(const Client& client) {
        return client.session->player().inventory().at(0);
    }

    std::filesystem::path writeFile(const std::string& name, const std::vector<std::uint8_t>& bytes) {
        const auto path = std::filesystem::temp_directory_path() / name;
        std::ofstream{path, std::ios::binary}.write(reinterpret_cast<const char*>(bytes.data()),
                                                    static_cast<std::streamsize>(bytes.size()));
        return path;
    }

    // PNG 2×1: зліва червона точка, справа синя
    const std::vector<std::uint8_t> RED_BLUE_PNG{
            0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00, 0x0d, 0x49, 0x48, 0x44, 0x52, 0x00, 0x00,
            0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x08, 0x02, 0x00, 0x00, 0x00, 0x7b, 0x40, 0xe8, 0xdd, 0x00, 0x00, 0x00,
            0x0d, 0x49, 0x44, 0x41, 0x54, 0x78, 0x9c, 0x63, 0xf8, 0xcf, 0x00, 0x04, 0xff, 0x01, 0x07, 0x00, 0x01, 0xff,
            0xe2, 0x23, 0x9e, 0x59, 0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4e, 0x44, 0xae, 0x42, 0x60, 0x82,
    };
}  // namespace

TEST_CASE("мапа: мод дає картинку, клієнт отримує її, коли попросить") {
    server::Server server;
    goodrock::Server* api = nullptr;
    addMod(server, [&](goodrock::Server& s) {
        api = &s;
        CHECK(s.setMap("test:red", filled({.red = 200, .green = 10, .blue = 20})));
        CHECK_FALSE(s.setMap("test:short", {}));
        giveOnCommand(s);
    });
    Client player;
    player.join(server);
    player.take();

    player.command("/give test:red");
    server.tick();
    const auto id = game::Maps::idOf("test:red");
    CHECK(id > 0);
    CHECK(firstSlot(player).id == world::itemId("minecraft:filled_map"));
    CHECK(firstSlot(player).map == id);
    CHECK(shownMaps(player.take()).size() == 1);  // мапа одразу в руці: сервер показує її, не чекаючи запиту
    server.tick();
    CHECK(shownMaps(player.take()).empty());

    askMap(player, id);
    server.tick();
    auto maps = shownMaps(player.take());
    REQUIRE(maps.size() == 1);
    CHECK(maps[0].id == id);
    CHECK(maps[0].pixels[0] == 200);
    CHECK(maps[0].pixels[1] == 10);
    CHECK(maps[0].pixels[2] == 20);
    CHECK(maps[0].pixels[3] == 255);

    // мод замінив картинку: хто її бачив, отримує нову сам
    api->setMap("test:red", filled({.blue = 255}));
    server.tick();
    maps = shownMaps(player.take());
    REQUIRE(maps.size() == 1);
    CHECK(maps[0].pixels[0] == 0);
    CHECK(maps[0].pixels[2] == 255);
    server.tick();
    CHECK(shownMaps(player.take()).empty());
}

TEST_CASE("мапа: невідома картинка й невідома команда") {
    server::Server server;
    goodrock::Server* api = nullptr;
    addMod(server, [&](goodrock::Server& s) {
        api = &s;
        giveOnCommand(s);
        s.addCommand("broken", [](goodrock::Player&, std::string_view) { throw std::runtime_error("зламана"); });
    });
    Client player;
    player.join(server);
    player.take();

    player.command("/give test:later");
    player.command("/broken");
    player.command("/немає такої");
    askMap(player, game::Maps::idOf("test:later"));
    server.tick();
    const auto packets = player.take();
    CHECK(shownMaps(packets).empty());
    CHECK(shownTexts(packets) == std::vector<ShownText>{{"", "ні"}, {"", "§cНевідома команда /немає такої"}});

    api->setMap("test:later", filled({}));  // клієнт просив її раніше, ніж мод дав
    server.tick();
    CHECK(shownMaps(player.take()).size() == 1);
}

TEST_CASE("мапа: дві різні картинки не складаються в один стак і переживають викидання") {
    server::Server server{std::make_shared<storage::MemoryStore>(), std::make_shared<BareHills>()};
    addMod(server, [](goodrock::Server& s) {
        s.setMap("test:a", filled({}));
        s.setMap("test:b", filled({}));
        giveOnCommand(s);
    });
    Client player;
    player.join(server);
    player.command("/give test:a");
    player.command("/give test:b");
    server.tick();
    auto& inventory = player.session->player().inventory();
    CHECK(inventory.at(0).map == game::Maps::idOf("test:a"));
    CHECK(inventory.at(1).map == game::Maps::idOf("test:b"));

    player.move({8.5f, 16.f, 8.5f});
    server.tick();
    player.drop(1, 423, 1);
    server.tick();
    CHECK(inventory.at(1).empty());
    // політала й упала попереду, йдемо по неї
    for (int step = 0; step < 60 && inventory.at(1).empty(); ++step) {
        player.move({8.5f, 16.f, 8.5f + 0.1f * static_cast<float>(step)});
        server.tick();
        server.tick();
    }
    CHECK(inventory.at(1).map == game::Maps::idOf("test:b"));
}

TEST_CASE("мапа: картинка зберігається у світі й лишається без мода") {
    const auto store = std::make_shared<storage::MemoryStore>();
    const auto generator = std::make_shared<BareHills>();
    const auto id = game::Maps::idOf("test:red");
    {
        server::Server server{store, generator};
        addMod(server, [](goodrock::Server& s) { s.setMap("test:red", filled({.red = 200})); });
        server.stop();
    }

    server::Server server{store, generator};
    addMod(server, giveOnCommand);  // картинку вже ніхто не дає
    Client player;
    player.join(server);
    player.take();
    player.command("/give test:red");
    askMap(player, id);
    server.tick();
    CHECK(firstSlot(player).map == id);
    const auto maps = shownMaps(player.take());
    REQUIRE(maps.size() == 1);
    CHECK(maps[0].pixels[0] == 200);
    CHECK(maps[0].pixels[3] == 255);
}

TEST_CASE("мапа: клієнт просить картинку ще до того, як з'явився у світі") {
    const auto store = std::make_shared<storage::MemoryStore>();
    server::Server server{store, std::make_shared<BareHills>()};
    addMod(server, [](goodrock::Server& s) { s.setMap("test:red", filled({.red = 200})); });
    Client player;
    // мапа лежить в інвентарі з минулого разу: клієнт бачить її одразу і питає лише раз
    player.beforeSpawn = [&] { askMap(player, game::Maps::idOf("test:red")); };
    player.join(server);
    const auto maps = shownMaps(player.take());
    REQUIRE(maps.size() == 1);
    CHECK(maps[0].pixels[0] == 200);
}

TEST_CASE("мапа: та сама картинка не пишеться вдруге, а зіпсована не заважає") {
    game::Maps::Pixels red(game::Maps::BYTES, 1);
    const auto store = std::make_shared<storage::MemoryStore>();
    server::MapStore saved{store};
    tf::Executor executor{1};
    game::Maps maps;
    maps.set(5, red);
    saved.update(executor, maps);
    executor.wait_for_all();
    CHECK(saved.load(5) == red);
    CHECK_FALSE(saved.load(6));

    game::Maps again;
    again.setSource([&](std::int64_t id) { return saved.load(id); });
    again.set(5, red);
    CHECK(again.takeUnsaved().empty());
    CHECK(again.takeChanges().empty());
    again.set(5, game::Maps::Pixels(game::Maps::BYTES, 2));
    CHECK(again.takeUnsaved().size() == 1);

    store->put({{.key = "map:7", .value = {1, 2, 3}}});
    CHECK_FALSE(saved.load(7));
    again.set(7, red);
    CHECK(again.takeUnsaved().size() == 1);
}

TEST_CASE("мапа: якщо запис не вдався, картинка пишеться ще раз") {
    class BrokenOnce final : public storage::KeyValueStore {
    public:
        std::optional<storage::Bytes> get(const std::string& key) const override {
            return store_.get(key);
        }
        void put(const std::vector<storage::Record>& records) override {
            if (std::exchange(broken_, false)) {
                throw std::runtime_error("диск");
            }
            store_.put(records);
        }

    private:
        storage::MemoryStore store_;
        bool broken_ = true;
    };
    const game::Maps::Pixels red(game::Maps::BYTES, 1);
    server::MapStore saved{std::make_shared<BrokenOnce>()};
    tf::Executor executor{1};
    game::Maps maps;
    maps.set(5, red);
    saved.update(executor, maps);
    executor.wait_for_all();
    CHECK_FALSE(saved.load(5));
    saved.update(executor, maps);
    executor.wait_for_all();
    CHECK(saved.load(5) == red);
}

TEST_CASE("мапа: зберігається з гравцем і в скрині") {
    const auto map = game::Maps::idOf("test:a");
    const auto id = world::itemId("minecraft:filled_map");
    game::PlayerData player;
    player.inventory.put(3, id, 1, 0, map);
    CHECK(game::unpackPlayer(game::packPlayer(player)).inventory.at(3).map == map);

    world::Chunk chunk{world::airBlock()};
    world::Container chest;
    chest.slots.resize(27);
    chest.slots[5] = {.id = id, .count = 1, .map = map};
    chunk.setEntity(0, chest);
    const auto copy = world::unpackChunk(world::packChunk(chunk));
    REQUIRE(copy.entities().size() == 1);
    CHECK(std::get<world::Container>(copy.entities()[0].entity).slots[5].map == map);
}

TEST_CASE("мапи немає в креативному меню") {
    for (const auto* item : world::creativeMenu()) {
        CHECK(item->name != "minecraft:filled_map");
    }
    CHECK(world::creativeMenu().size() == world::items().all().size() - 1);
}

TEST_CASE("картинка з файлу вписується в мапу й не псує пропорцій") {
    const auto file = writeFile("goodrock_map_test.png", RED_BLUE_PNG);
    const auto pixels = mod::loadPicture(file);
    REQUIRE(pixels.size() == game::Maps::BYTES);
    const auto at = [&](int x, int y) {
        const auto* p = &pixels[static_cast<std::size_t>((y * game::Maps::SIZE + x) * 4)];
        return std::vector<int>{p[0], p[1], p[2], p[3]};
    };
    CHECK(at(0, 64) == std::vector{255, 0, 0, 255});
    CHECK(at(127, 64) == std::vector{0, 0, 255, 255});
    CHECK(at(0, 10) == std::vector{0, 0, 0, 0});  // 2×1: згори й знизу порожньо
    CHECK(at(0, 120) == std::vector{0, 0, 0, 0});

    CHECK_THROWS_AS(mod::loadPicture("немає.png"), std::runtime_error);
    CHECK_THROWS_AS(mod::loadPicture(writeFile("goodrock_map_test.txt", {1, 2, 3})), std::runtime_error);
}

TEST_CASE("дані предмета: зношеність і номер мапи") {
    protocol::BinaryWriter w;
    protocol::writeItemData(w, 7, 0x1122334455667788);
    protocol::BinaryReader r{w.data()};
    const auto length = r.varuint();
    CHECK(length == r.remaining());
    CHECK(r.le<std::uint16_t>() == 0xffff);
    r.bytes(1 + 1 + 2);
    CHECK(r.u8() == 3);
    r.bytes(2 + 6);
    CHECK(r.i32() == 7);
    CHECK(r.u8() == 4);
    r.bytes(2 + 8);
    CHECK(r.le<std::uint64_t>() == 0x1122334455667788);
    CHECK(r.u8() == 0);
    CHECK(r.remaining() == 8);
}

TEST_CASE("мапа місцевості: номер пам'ятає своє місце") {
    using game::Maps;
    for (const Maps::Region region : {Maps::Region{0, 0}, {-1, 1}, {5, -7}, {-200000, 200000}}) {
        const auto map = Maps::terrainId(region, 0xffffffff);
        CHECK(map > 0);
        CHECK(Maps::regionOf(map) == region);
        CHECK(Maps::regionOf(Maps::terrainId(region, 0)) == region);
    }
    CHECK_FALSE(Maps::regionOf(Maps::idOf("pictures:rainbow")));
    CHECK_FALSE(Maps::regionOf(0));

    Maps maps;
    std::mt19937 random{1};
    CHECK(Maps::regionOf(game::MapPainter::create(maps, 63, -64, random)) == Maps::Region{0, 0});
    CHECK(Maps::regionOf(game::MapPainter::create(maps, 64, -65, random)) == Maps::Region{1, -1});
}

TEST_CASE("мапа місцевості: у кожного блока є колір, крім повітря і скла") {
    const auto types = world::vanillaBlocks();
    for (const auto& item : world::items().all()) {
        const auto* block = types.find(world::items().blockOf(item.id));
        if (block && item.name != "minecraft:glass" && item.name != "minecraft:glass_pane") {
            INFO(item.name);
            CHECK(world::mapColor(types.get<world::BlockType>(*block)->name));
        }
    }
    CHECK_FALSE(world::mapColor("minecraft:air"));
    CHECK_FALSE(world::mapColor("minecraft:glass"));
    CHECK_FALSE(world::mapColor("minecraft:glass_pane"));
    CHECK(world::mapColor("minecraft:stripped_dark_oak_log") != world::mapColor("minecraft:oak_log"));
}

TEST_CASE("мапа місцевості: колір, схили, вода і скло") {
    world::BlockStorage blocks{0};  // чанк (0, 0)
    const auto put = [&](int x, int y, int z, std::string_view name) {
        REQUIRE(blocks.setBlock(x, y, z, blocks.types().find(name)->hash));
    };
    for (int x = 0; x < 16; ++x) {
        for (int z = 0; z < 16; ++z) {
            put(x, 200, z, "minecraft:sand");
        }
    }
    put(4, 201, 4, "minecraft:snow");
    put(8, 210, 8, "minecraft:glass");
    for (int y = 201; y <= 212; ++y) {
        put(12, y, 12, "minecraft:water");
    }

    game::Maps maps;
    game::MapPainter painter;
    std::mt19937 random{1};
    const auto map = game::MapPainter::create(maps, 0, 0, random);
    for (std::uint64_t tick = 0; tick < 32; ++tick) {
        painter.paint(blocks, maps, map, 0, 0, tick);
    }
    const auto at = [&](int x, int z) {
        // (0, 0) світу це середина мапи
        const auto* p = maps.find(map)->data() + ((z + 64) * 128 + x + 64) * 4;
        return std::vector<int>{p[0], p[1], p[2], p[3]};
    };
    const std::vector sand{247 * 220 / 255, 233 * 220 / 255, 163 * 220 / 255, 255};
    CHECK(at(2, 2) == sand);
    CHECK(at(4, 4) == std::vector{255, 255, 255, 255});                                  // вище за північного сусіда
    CHECK(at(4, 5) == std::vector{247 * 180 / 255, 233 * 180 / 255, 163 * 180 / 255, 255});  // нижче
    CHECK(at(8, 8) == sand);                                                             // крізь скло
    CHECK(at(12, 12) == std::vector{64 * 180 / 255, 64 * 180 / 255, 180, 255});          // глибока вода темна
    CHECK(at(-1, 0) == std::vector{0, 0, 0, 0});                                         // чанк не завантажений

    CHECK(maps.takeTiles().size() == 1);
    painter.paint(blocks, maps, map, 0, 0, 18);  // нічого не змінилося: слати нічого
    for (std::uint64_t tick = 0; tick < 32; ++tick) {
        painter.paint(blocks, maps, map, 0, 0, tick);
    }
    CHECK(maps.takeTiles().empty());
    for (std::uint64_t tick = 0; tick < 32; ++tick) {
        put(1, 201, 1, tick % 2 == 0 ? "minecraft:snow" : "minecraft:air");
        painter.paint(blocks, maps, map, 1000, 0, tick);  // гравець далеко від мапи
    }
    CHECK(maps.takeTiles().empty());
}

TEST_CASE("порожня мапа: правою кнопкою стає намальованою") {
    const auto store = std::make_shared<storage::MemoryStore>();
    const auto generator = std::make_shared<BareHills>();
    const auto empty = world::itemId("minecraft:empty_map");
    const auto filled = world::itemId("minecraft:filled_map");
    std::int64_t map = 0;
    {
        server::Server server{store, generator};
        Client player;
        player.join(server);
        auto& hero = player.session->player();
        auto& inventory = hero.inventory();
        hero.setMode(game::GameMode::SURVIVAL);
        inventory.put(0, empty, 2);
        player.hold(0);
        useInAir(player, true);  // кнопку просто тримають
        server.tick();
        CHECK(inventory.at(0).count == 2);

        useInAir(player);
        server.tick();
        CHECK(inventory.at(0).id == empty);
        CHECK(inventory.at(0).count == 1);
        int slot = 1;
        while (slot < game::Inventory::SLOTS && inventory.at(slot).id != filled) {
            ++slot;
        }
        REQUIRE(slot < game::Inventory::SLOTS);

        useInAir(player);
        server.tick();
        REQUIRE(inventory.at(0).id == filled);
        map = inventory.at(0).map;
        CHECK(map != inventory.at(slot).map);  // те саме місце, але мапи різні
        player.take();

        askMap(player, map);
        server.tick();
        auto shown = shownMaps(player.take());
        // на запит іде вся, далі шматками
        CHECK(std::ranges::count(shown, 128, &ShownMap::width) == 1);
        int tiles = 0;
        for (int i = 0; i < 40; ++i) {
            server.tick();
            for (const auto& part : shownMaps(player.take())) {
                CHECK(part.id == map);
                CHECK(part.width == 16);
                CHECK(part.height == 16);
                CHECK(part.x % 16 == 0);
                CHECK(part.y <= 112);
                ++tiles;
            }
        }
        CHECK(tiles > 10);
        server.stop();
    }

    // після перезапуску намальоване лишається
    server::MapStore saved{store};
    const auto pixels = saved.load(map);
    REQUIRE(pixels);
    CHECK((*pixels)[(64 * 128 + 64) * 4 + 3] == 255);
}

TEST_CASE("порожня мапа: у творчості лишається в руці") {
    server::Server server{std::make_shared<storage::MemoryStore>(), std::make_shared<BareHills>()};
    Client player;
    player.join(server);
    auto& hero = player.session->player();
    hero.setMode(game::GameMode::CREATIVE);
    hero.inventory().put(0, world::itemId("minecraft:empty_map"), 1);
    player.hold(0);
    useInAir(player);
    server.tick();
    CHECK(hero.inventory().at(0).id == world::itemId("minecraft:empty_map"));
    CHECK(hero.inventory().at(1).id == world::itemId("minecraft:filled_map"));
    CHECK(game::Maps::regionOf(hero.inventory().at(1).map));
}
