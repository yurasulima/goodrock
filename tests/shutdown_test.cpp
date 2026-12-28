#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <taskflow/taskflow.hpp>
#include <vector>

#include "Client.hpp"
#include "game/PlayerData.hpp"
#include "storage/MemoryStore.hpp"
#include "world/BlockStorage.hpp"
#include "world/ChunkCodec.hpp"
#include "world/ChunkLoader.hpp"
#include "world/ChunkSource.hpp"
#include "world/block/Blocks.hpp"

using namespace gc;

namespace {
    // база, у якій зіпсувався один чанк
    class BrokenStore final : public storage::KeyValueStore {
    public:
        explicit BrokenStore(std::string key) : key_{std::move(key)} {}

        std::optional<storage::Bytes> get(const std::string& key) const override {
            if (key == key_) {
                throw std::runtime_error("диск не читається");
            }
            return std::nullopt;
        }
        void put(const std::vector<storage::Record>&) override {}

    private:
        std::string key_;
    };
}  // namespace

TEST_CASE("зупинка дописує світ і гравців на диск") {
    const auto store = std::make_shared<storage::MemoryStore>();
    server::Server server{store};
    test::Client client{"Тест", "42"};
    client.join(server);
    client.move({8.5f, 16.f, 8.5f});
    client.breakBlock(8, 15, 8);
    for (int i = 0; i < 5; ++i) {  // набагато менше, ніж 100 тіків до звичайного збереження
        server.tick();
    }
    REQUIRE_FALSE(store->get(world::chunkKey(0, 0)));

    server.stop();

    const auto chunk = store->get(world::chunkKey(0, 0));
    REQUIRE(chunk);
    CHECK(world::unpackChunk(*chunk).getBlock(8, 15, 8) == world::airBlock());
    CHECK(store->get(game::playerKey("42")));
}

TEST_CASE("зупинка чекає ігровий потік") {
    const auto store = std::make_shared<storage::MemoryStore>();
    server::Server server{store};
    server.start();
    server.stop();
    server.stop();  // вдруге теж безпечно
    SUCCEED();
}

TEST_CASE("чанк, що не читається, лишається в базі під іншим ключем") {
    const auto store = std::make_shared<storage::MemoryStore>();
    auto bytes = world::packChunk(world::Chunk{world::blocks::GOLD_BLOCK.hash});
    bytes[0] = 99;  // версія, якої ми ще не знаємо
    store->put({{world::chunkKey(0, 0), bytes}});

    world::ChunkSource{store}.load(0, 0);  // замість нього генератор дає новий

    CHECK(store->get("broken:" + world::chunkKey(0, 0)) == bytes);
}

TEST_CASE("помилка бази не займає місце в черзі чанків") {
    tf::Executor executor{2};
    world::BlockStorage blocks{0};
    world::ChunkLoader loader{world::ChunkSource{std::make_shared<BrokenStore>(world::chunkKey(5, 5))}};

    loader.request(executor, blocks, 5, 5);
    loader.request(executor, blocks, 6, 5);
    executor.wait_for_all();
    loader.collect(blocks);
    CHECK(loader.pending() == 0);
    CHECK(blocks.chunk(5, 5) == nullptr);  // не вигадуємо новий, щоб не затерти старий
    CHECK(blocks.chunk(6, 5) != nullptr);

    loader.request(executor, blocks, 5, 5);  // вдруге вже не питаємо
    CHECK(loader.pending() == 0);
}
