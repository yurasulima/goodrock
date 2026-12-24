#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace gc::world {

    // Поки що один sub-chunk: y від 0 до 15
    class Chunk {
    public:
        static constexpr int SIZE = 16;
        static constexpr int HEIGHT = SIZE * 2;
        explicit Chunk(std::int32_t fillBlock) {
            blocks_.fill(fillBlock);
        }

        void setBlock(int x, int y, int z, std::int32_t block) {
            blocks_.at(index(x, y, z)) = block;
        }

        std::vector<std::uint8_t> serialize() const;
        std::int32_t getBlock(int x, int y, int z) const {
            return blocks_.at(index(x, y, z));
        }
    private:
        static int index(int x, int y, int z) {
            return (x * SIZE + z) * HEIGHT + y;
        }

        std::array<std::int32_t, SIZE * SIZE * HEIGHT> blocks_{};
    };

}  // namespace gc::world