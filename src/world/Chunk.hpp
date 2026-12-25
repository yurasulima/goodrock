#pragma once

#include <cstdint>
#include <utility>
#include <vector>

#include "PalettedStorage.hpp"

namespace gc::world {
    // Стовпець 16x384x16: 24 куби один над одним
    class Chunk {
    public:
        static constexpr int SIZE = 16;
        static constexpr int MIN_Y = -64;
        static constexpr int HEIGHT = 384;  // найвищий блок: 319
        static constexpr int SUB_CHUNKS = HEIGHT / SIZE;

        explicit Chunk(std::int32_t fillBlock) : subChunks_(SUB_CHUNKS, PalettedStorage{fillBlock}) {}
        explicit Chunk(std::vector<PalettedStorage> subChunks) : subChunks_{std::move(subChunks)} {}

        static bool insideHeight(int y) {
            return y >= MIN_Y && y < MIN_Y + HEIGHT;
        }

        // y від -64 до 319, x і z від 0 до 15
        std::int32_t getBlock(int x, int y, int z) const {
            const int fromBottom = y - MIN_Y;
            return subChunks_.at(fromBottom / SIZE).get(x, fromBottom % SIZE, z);
        }

        void setBlock(int x, int y, int z, std::int32_t block) {
            const int fromBottom = y - MIN_Y;
            subChunks_.at(fromBottom / SIZE).set(x, fromBottom % SIZE, z, block);
        }

        const std::vector<PalettedStorage>& subChunks() const {
            return subChunks_;
        }

    private:
        std::vector<PalettedStorage> subChunks_;  // знизу вгору
    };
}  // namespace gc::world
