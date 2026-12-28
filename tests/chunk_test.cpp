#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "protocol/Types.hpp"
#include "server/ChunkCache.hpp"
#include "server/ChunkEncoder.hpp"
#include "storage/MemoryStore.hpp"
#include "world/ChunkCodec.hpp"
#include "world/ChunkLoader.hpp"
#include "world/ChunkSaver.hpp"
#include "world/gen/HillsGenerator.hpp"
#include "world/block/Blocks.hpp"

using namespace gc;
using namespace gc::world;

namespace {
    // щоразу не вдається записати
    class BrokenStore final : public storage::KeyValueStore {
    public:
        std::optional<storage::Bytes> get(const std::string&) const override {
            return std::nullopt;
        }
        void put(const std::vector<storage::Record>&) override {
            throw std::runtime_error("диск заповнений");
        }
    };
}  // namespace

TEST_CASE("чанк тримає блоки на межах кубів і висоти") {
    Chunk chunk{airBlock()};
    for (const int y : {-64, -49, -48, -1, 0, 15, 16, 319}) {
        chunk.setBlock(15, y, 0, y + 1000);
    }
    for (const int y : {-64, -49, -48, -1, 0, 15, 16, 319}) {
        CHECK(chunk.getBlock(15, y, 0) == y + 1000);
        CHECK(chunk.getBlock(14, y, 0) == airBlock());
    }
    CHECK(Chunk::insideHeight(-64));
    CHECK(Chunk::insideHeight(319));
    CHECK_FALSE(Chunk::insideHeight(-65));
    CHECK_FALSE(Chunk::insideHeight(320));
}

TEST_CASE("закодований чанк має 24 куби зі своїми номерами") {
    const auto payload = server::encodeChunk(Chunk{airBlock()});
    protocol::BinaryReader r{payload};
    for (int y = -4; y < 20; ++y) {
        CHECK(r.u8() == 9);
        CHECK(r.u8() == 1);
        CHECK(static_cast<std::int8_t>(r.u8()) == y);
        CHECK(r.u8() == 1);  // один блок на весь куб: 0 бітів, мережевий формат
        CHECK(r.varint() == airBlock());
    }
    r.u8();
    r.varint();       // біом
    r.bytes(23 + 1);  // решта біомів і border blocks
    CHECK(r.remaining() == 0);
}

TEST_CASE("генератор завжди дає той самий чанк із бедроком унизу") {
    CHECK(packChunk(HillsGenerator{}.generate(12, -7)) == packChunk(HillsGenerator{}.generate(12, -7)));
    CHECK(packChunk(HillsGenerator{}.generate(12, -7)) != packChunk(HillsGenerator{}.generate(13, -7)));
    const auto chunk = HillsGenerator{}.generate(12, -7);
    for (int x = 0; x < 16; ++x) {
        for (int z = 0; z < 16; ++z) {
            CHECK(chunk.getBlock(x, 0, z) == blocks::BEDROCK.hash);
        }
    }
}

TEST_CASE("дані чанка чужої версії або з неможливою палітрою не читаються") {
    auto bytes = packChunk(Chunk{airBlock()});
    REQUIRE_NOTHROW(unpackChunk(bytes));
    auto version = bytes;
    version[0] = 99;
    CHECK_THROWS(unpackChunk(version));
    auto bits = bytes;
    bits[1] = 7;  // такого розміру номера не буває
    CHECK_THROWS(unpackChunk(bits));
    CHECK_THROWS(unpackChunk({}));
    CHECK(chunkKey(-1, 11) != chunkKey(-11, 1));
}

TEST_CASE("завантажувач готує чанк у фоні й один раз") {
    tf::Executor executor{2};
    BlockStorage storage{0};
    ChunkLoader loader{ChunkSource{}};
    loader.request(executor, storage, 5, 5);
    loader.request(executor, storage, 5, 5);
    executor.wait_for_all();
    CHECK(storage.chunk(5, 5) == nullptr);  // у світ потрапляє лише через collect
    loader.collect(storage);
    REQUIRE(storage.chunk(5, 5) != nullptr);
    CHECK(storage.size() == 2);
    loader.request(executor, storage, 0, 0);  // уже є
    executor.wait_for_all();
    loader.collect(storage);
    CHECK(storage.size() == 2);
}

TEST_CASE("завантажувач не бере більше 64 чанків одразу") {
    tf::Executor executor{2};
    BlockStorage storage{0};
    ChunkLoader loader{ChunkSource{}};
    for (int x = 1; x <= 100; ++x) {
        loader.request(executor, storage, x, 0);
    }
    executor.wait_for_all();
    loader.collect(storage);
    CHECK(storage.size() == 1 + 64);
}

TEST_CASE("завантажений чанк не затирає змін гравця") {
    BlockStorage storage{0};
    storage.setBlock(1, 20, 1, blocks::GLASS.hash);
    storage.insert(0, 0, Chunk{airBlock()});
    CHECK(storage.getBlock(1, 20, 1) == blocks::GLASS.hash);
}

TEST_CASE("чанк, який не записався, лишається в пам'яті") {
    tf::Executor executor{1};
    BlockStorage storage{0};
    ChunkSaver saver{std::make_shared<BrokenStore>()};
    storage.setBlock(1, 20, 1, blocks::GLASS.hash);
    for (int i = 0; i < 3; ++i) {
        saver.update(executor, storage);
        executor.wait_for_all();
    }
    CHECK(storage.unload([](int, int) { return false; }).empty());
    CHECK(storage.getBlock(1, 20, 1) == blocks::GLASS.hash);
}

TEST_CASE("зміна під час запису не губиться") {
    BlockStorage storage{0};
    storage.setBlock(1, 20, 1, blocks::GLASS.hash);
    CHECK(storage.beginSave().size() == 1);
    storage.setBlock(1, 21, 1, blocks::GLASS.hash);  // запис ще триває
    storage.endSave(true);
    CHECK(storage.beginSave().size() == 1);  // чанк треба записати ще раз
    storage.endSave(true);
    CHECK(storage.beginSave().empty());
}

TEST_CASE("кеш чанків віддає те саме, поки його не скинути") {
    BlockStorage storage{1};
    server::ChunkCache cache{storage};
    const auto before = cache.get(1);
    storage.setBlock(1, 20, 1, blocks::GLASS.hash);
    CHECK(cache.get(1) == before);
    cache.invalidate();
    CHECK(cache.get(1) != before);
    CHECK(cache.payload(50, 50) == server::flatChunkPayload());  // незавантажений
}
