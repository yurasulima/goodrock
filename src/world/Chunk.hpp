#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace gc::world {

    // Поки що один sub-chunk: y від 0 до 15
    class Chunk {
    public:
        static constexpr int SIZE = 16;

        explicit Chunk(std::int32_t fillBlock) {
            blocks_.fill(fillBlock);
        }

        void setBlock(int x, int y, int z, std::int32_t block) {
            blocks_.at(index(x, y, z)) = block;
        }

        std::vector<std::uint8_t> serialize() const;

    private:
        static int index(int x, int y, int z) {
            return (x * SIZE + z) * SIZE + y;
        }

        std::array<std::int32_t, SIZE * SIZE * SIZE> blocks_{};
    };

}  // namespace gc::world