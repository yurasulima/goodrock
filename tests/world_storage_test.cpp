#include <catch2/catch_test_macros.hpp>

#include "world/BlockStorage.hpp"
#include "world/block/Blocks.hpp"

using namespace gc::world;

TEST_CASE("BlockStorage читає плоский світ") {
    const BlockStorage storage{4};

    CHECK(storage.getBlock(0, 16, 0) == airBlock());
    CHECK(storage.getBlock(0, 15, 0) != airBlock());
    CHECK(storage.getBlock(-1, 15, -1) != airBlock());
    CHECK(storage.getBlock(1000, 15, 0) == airBlock());
}

TEST_CASE("setBlock міняє лише один блок") {
    BlockStorage storage{4};
    const auto neighbour = storage.getBlock(-16, 5, 33);

    REQUIRE(storage.setBlock(-17, 5, 33, airBlock()));
    CHECK(storage.getBlock(-17, 5, 33) == airBlock());
    CHECK(storage.getBlock(-16, 5, 33) == neighbour);
    CHECK_FALSE(storage.setBlock(0, 320, 0, airBlock()));
}

TEST_CASE("BlockStorage запам'ятовує зміни") {
    BlockStorage storage{0};
    storage.setBlock(1, 5, 2, airBlock());
    storage.setBlock(1000, 5, 0, airBlock());  // чанка немає, зміни теж

    const auto changes = storage.takeChanges();
    REQUIRE(changes.size() == 1);
    CHECK(changes[0].x == 1);
    CHECK(changes[0].block == airBlock());
    CHECK(storage.takeChanges().empty());  // вдруге вже порожньо
}

TEST_CASE("unload лишає потрібні та змінені чанки") {
    BlockStorage storage{2};                    // 5x5 = 25 чанків
    storage.setBlock(-32, 5, -32, airBlock());  // чанк (-2, -2)

    const auto removed = storage.unload([](int cx, int cz) { return cx == 1 && cz == -1; });
    CHECK(removed.size() == 23);
    CHECK(storage.chunk(1, -1) != nullptr);   // потрібний
    CHECK(storage.chunk(-2, -2) != nullptr);  // змінений
    CHECK(storage.chunk(0, 0) == nullptr);
}
