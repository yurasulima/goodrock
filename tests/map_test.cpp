#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <goodrock/Mod.hpp>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "BareHills.hpp"
#include "Client.hpp"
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
            for (const int expected : {128, 128, 0, 0}) {
                CHECK(r.boolean());
                CHECK(r.varint() == expected);
            }
            CHECK(r.boolean());
            CHECK(r.varuint() == 128 * 128);
            const auto pixels = r.bytes(128 * 128 * 4);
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
