#include <catch2/catch_test_macros.hpp>

#include <array>
#include <random>

#include "world/PalettedStorage.hpp"

using gc::world::PalettedStorage;

TEST_CASE("куб з одного блока не займає слів") {
    const PalettedStorage storage{7};
    CHECK(storage.get(0, 0, 0) == 7);
    CHECK(storage.get(15, 15, 15) == 7);
    CHECK(storage.bits() == 0);
    CHECK(storage.words().empty());
}

TEST_CASE("PalettedStorage поводиться як звичайний масив") {
    for (const int kinds : {2, 5, 17, 65, 300, 5000}) {
        PalettedStorage storage{0};
        std::array<std::int32_t, PalettedStorage::VOLUME> expected{};
        std::mt19937 random{42};

        for (int i = 0; i < 20'000; ++i) {
            const int x = random() % 16;
            const int y = random() % 16;
            const int z = random() % 16;
            const auto block = static_cast<std::int32_t>(random() % kinds);
            storage.set(x, y, z, block);
            expected[(x * 16 + z) * 16 + y] = block;
        }

        bool same = true;
        for (int x = 0; x < 16; ++x) {
            for (int z = 0; z < 16; ++z) {
                for (int y = 0; y < 16; ++y) {
                    same = same && storage.get(x, y, z) == expected[(x * 16 + z) * 16 + y];
                }
            }
        }
        CHECK(same);
    }
}