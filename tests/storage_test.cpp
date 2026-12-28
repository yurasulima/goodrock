#include <catch2/catch_test_macros.hpp>
#include <memory>

#include "storage/MemoryStore.hpp"
#include "world/ChunkCodec.hpp"
#include "world/ChunkSaver.hpp"
#include "world/ChunkSource.hpp"
#include "world/block/Blocks.hpp"
using namespace gc;
using namespace gc::world;

TEST_CASE("чанк переживає запис і читання") {
    auto chunk = ChunkSource{}.load(-20, 13);
    chunk.setBlock(3, 319, 7, blocks::GLASS.hash);
    chunk.setBlock(3, -64, 7, blocks::OAK_LOG.hash);
    const auto copy = unpackChunk(packChunk(chunk));

    int different = 0;
    for (int x = 0; x < 16; ++x) {
        for (int z = 0; z < 16; ++z) {
            for (int y = -64; y < 320; ++y) {
                different += chunk.getBlock(x, y, z) != copy.getBlock(x, y, z);
            }
        }
    }
    CHECK(different == 0);
}

TEST_CASE("зіпсований чанк не читається") {
    auto bytes = packChunk(ChunkSource{}.load(0, 0));
    bytes.resize(bytes.size() / 2);
    CHECK_THROWS(unpackChunk(bytes));
}

TEST_CASE("чанк зі сховища важливіший за генератор") {
    auto chunk = ChunkSource{}.load(0, 0);
    chunk.setBlock(1, 20, 2, blocks::GLASS.hash);
    const auto store = std::make_shared<storage::MemoryStore>();
    store->put({{chunkKey(0, 0), packChunk(chunk)}});

    const ChunkSource source{store};
    CHECK(source.load(0, 0).getBlock(1, 20, 2) == blocks::GLASS.hash);
    CHECK(source.load(5, 5).getBlock(1, 20, 2) != blocks::GLASS.hash);  // цього в сховищі немає
}

TEST_CASE("збережений блок є після перезапуску") {
    const auto store = std::make_shared<storage::MemoryStore>();
    {
        BlockStorage blocks{0, ChunkSource{store}};
        blocks.setBlock(1, 20, 2, blocks::GLASS.hash);
        tf::Executor executor{1};
        ChunkSaver saver{store};
        CHECK(blocks.unload([](int, int) { return false; }).empty());  // ще не збережено
        saver.update(executor, blocks);
        executor.wait_for_all();
        saver.update(executor, blocks);
        CHECK(blocks.unload([](int, int) { return false; }).size() == 1);
    }
    const BlockStorage again{0, ChunkSource{store}};
    CHECK(again.getBlock(1, 20, 2) == blocks::GLASS.hash);
}
