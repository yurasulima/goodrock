#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "../mods/test_world/TestGenerator.hpp"
#include "Client.hpp"
#include "game/mobs/Mobs.hpp"
#include "mod/LoadedMod.hpp"
#include "mod/ModRegistry.hpp"
#include "server/ChunkEncoder.hpp"
#include "world/BlockStorage.hpp"
#include "world/ChunkCodec.hpp"
#include "world/block/Blocks.hpp"
#include "world/gen/Generator.hpp"

using namespace gc;
using namespace gc::test;

namespace {
    class TestWorldMod final : public goodrock::Mod {
    public:
        void onLoad(goodrock::Registry& registry) override {
            const test_world::TestGenerator generator{registry};
            registry.addGenerator("test", [generator](std::uint32_t) {
                return std::make_unique<test_world::TestGenerator>(generator);
            });
        }
        void onEnable(goodrock::Server& server) override {
            test_world::spawnMobs(server);
        }
    };

    mod::LoadedMod testWorldMod() {
        return {.name = "test_world", .library = nullptr, .mod = {new TestWorldMod, [](goodrock::Mod* old) {
                                                                      delete old;
                                                                  }}};
    }

    std::shared_ptr<const world::Generator> testGenerator() {
        std::vector<mod::LoadedMod> mods;
        mods.push_back(testWorldMod());
        world::Generators generators;
        REQUIRE(mod::registerMods(std::move(mods), generators).size() == 1);
        return generators.make("test", 1);
    }

    // текст таблички без переносів; порожньо, якщо таблички там немає
    std::string signAt(const world::BlockStorage& blocks, goodrock::Position at) {
        const auto* entity = blocks.entity(at.x, at.y, at.z);
        const auto* sign = entity ? std::get_if<world::Sign>(entity) : nullptr;
        auto text = sign ? sign->text : std::string{};
        std::erase(text, '\n');
        return text;
    }

    goodrock::Position placeOf(std::string_view name) {
        const auto it = std::ranges::find(test_world::BLOCKS, name);
        REQUIRE(it != std::end(test_world::BLOCKS));
        return test_world::BLOCK_GRID.place(static_cast<int>(it - std::begin(test_world::BLOCKS)));
    }

    // скільки мобів зі списку вміє ядро
    std::ptrdiff_t knownMobs() {
        return std::ranges::count_if(test_world::VANILLA_MOBS, [](std::string_view name) {
            return !game::mobs().find("minecraft:" + std::string{name}).empty();
        });
    }
}  // namespace

TEST_CASE("тестовий світ: кожен ванільний блок або стоїть, або підписаний табличкою") {
    const world::BlockStorage blocks{8, world::ChunkSource{nullptr, testGenerator()}};
    const auto& types = blocks.types();
    int index = 0;
    int missing = 0;
    for (const auto name : test_world::BLOCKS) {
        const auto [x, y, z] = test_world::BLOCK_GRID.place(index++);
        const auto id = "minecraft:" + std::string{name};
        INFO(id);
        if (!types.find(id)) {
            CHECK(signAt(blocks, {x, y, z}) == name);
            ++missing;
            continue;
        }
        // вода й грядка лежать у підлозі
        const auto* above = types.find(blocks.getBlock(x, y, z));
        const auto* floor = types.find(blocks.getBlock(x, y - 1, z));
        REQUIRE(above);
        REQUIRE(floor);
        CHECK((types.get<world::BlockType>(*above)->name == id || types.get<world::BlockType>(*floor)->name == id));
    }
    CHECK(missing > 0);
    CHECK(missing < index);
}

TEST_CASE("тестовий світ: у списку є все, що вміє ядро, і назви йдуть за алфавітом") {
    CHECK(std::ranges::is_sorted(test_world::BLOCKS));
    CHECK(std::ranges::adjacent_find(test_world::BLOCKS) == std::end(test_world::BLOCKS));
    CHECK(knownMobs() > 0);
}

TEST_CASE("тестовий світ: двері цілі, скриня відкривається, рядки таблички не довші за 22 знаки") {
    const world::BlockStorage blocks{8, world::ChunkSource{nullptr, testGenerator()}};
    const auto door = placeOf("wooden_door");
    const auto* top = blocks.types().find(blocks.getBlock(door.x, door.y + 1, door.z));
    REQUIRE(top);
    CHECK(blocks.types().isOn(*top, "upper_block_bit"));

    const auto chest = placeOf("chest");
    const auto* entity = blocks.entity(chest.x, chest.y, chest.z);
    REQUIRE(entity);
    CHECK(world::slotsOf(*entity).size() == 27);

    CHECK(test_world::wrap("waxed_copper_door") == "waxed_copper_\ndoor");
    CHECK(test_world::wrap("zombie") == "zombie");
    for (const auto name : test_world::BLOCKS) {
        const auto text = test_world::wrap(name);
        INFO(text);
        CHECK(std::ranges::count(text, '\n') <= 3);  // на табличці чотири рядки
        std::size_t longest = 0;
        for (std::size_t from = 0; from <= text.size();) {
            const auto to = std::min(text.find('\n', from), text.size());
            longest = std::max(longest, to - from);
            from = to + 1;
        }
        CHECK(longest <= 22);
    }
}

TEST_CASE("тестовий світ: моби стоять на місцях, а замість решти таблички") {
    server::Server server{std::make_shared<storage::MemoryStore>(), testGenerator()};
    server.addMod(testWorldMod());
    Client player;
    player.join(server);
    const auto count = [&](const std::vector<Received>& packets) {
        return std::ranges::count(packets, protocol::PacketId::ADD_ACTOR, &Received::id);
    };
    std::ptrdiff_t shown = 0;
    // zombie стоїть у дальньому ряду, підходимо ближче
    const auto it = std::ranges::find(test_world::VANILLA_MOBS, "zombie");
    const auto at = test_world::MOB_GRID.place(static_cast<int>(it - std::begin(test_world::VANILLA_MOBS)));
    for (int z = 0; z > at.z + 4; z -= 1) {
        player.move({0.5f, 1.f, static_cast<float>(z)});
        server.tick();
        shown += count(player.take());
    }
    CHECK(shown == knownMobs());
}

TEST_CASE("тестовий світ: зміни не зберігаються, тож він завжди свіжий") {
    const auto store = std::make_shared<storage::MemoryStore>();
    const auto generator = testGenerator();
    auto chunk = generator->generate(0, 0);
    chunk.setBlock(0, 5, 0, world::blocks::GLASS.hash);
    store->put({{world::chunkKey(0, 0), world::packChunk(chunk)}});
    CHECK(world::ChunkSource{store, generator}.load(0, 0).getBlock(0, 5, 0) == world::airBlock());
    CHECK(world::ChunkSource{store}.load(0, 0).getBlock(0, 5, 0) == world::blocks::GLASS.hash);
}

TEST_CASE("табличка: текст зберігається на диск і доходить до клієнта") {
    world::Chunk chunk{world::airBlock()};
    chunk.setBlock(1, 2, 3, world::blockHash("minecraft:standing_sign", {{"ground_sign_direction", 8}}));
    chunk.setEntity(world::Chunk::cellAt(1, 2, 3), world::Sign{.slots = {}, .text = "bamboo_\nblock"});

    const auto again = world::unpackChunk(world::packChunk(chunk));
    const auto* entity = again.entity(1, 2, 3);
    REQUIRE(entity);
    REQUIRE(std::holds_alternative<world::Sign>(*entity));
    CHECK(std::get<world::Sign>(*entity).text == "bamboo_\nblock");
    CHECK(server::nameOf(*entity) == "Sign");

    const auto bytes = server::encodeChunk(again);
    const std::string sent{bytes.begin(), bytes.end()};
    CHECK(sent.contains("FrontText"));
    CHECK(sent.contains("bamboo_\nblock"));
}
