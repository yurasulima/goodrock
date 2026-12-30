#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace gc::world {
    // Один шар блоків куба 16x16x16
    class PalettedStorage {
    public:
        static constexpr int SIZE = 16;
        static constexpr int VOLUME = SIZE * SIZE * SIZE;

        explicit PalettedStorage(std::int32_t fill);
        // готові дані з диска; std::runtime_error, якщо вони суперечливі
        PalettedStorage(int bits, std::vector<std::int32_t> palette, std::vector<std::uint32_t> words);

        std::int32_t get(int x, int y, int z) const;
        void set(int x, int y, int z, std::int32_t block);

        // скільки 32-бітних слів займає шар
        static int wordCount(int bits);
        int bits() const {
            return bits_;
        }
        const std::vector<std::int32_t>& palette() const {
            return palette_;
        }
        const std::vector<std::uint32_t>& words() const {
            return words_;
        }
        // байтів ОЗП
        std::size_t memory() const {
            return sizeof(*this) + palette_.capacity() * sizeof(palette_[0]) + words_.capacity() * sizeof(words_[0]);
        }

    private:
        static int cellAt(int x, int y, int z) {
            return (x << 8) | (z << 4) | y;
        }

        int indexAt(int cell) const;
        void setIndex(int cell, int index);
        void resize(int bits);

        int bits_ = 0;  // 0: увесь куб з одного блока
        std::vector<std::int32_t> palette_;
        std::vector<std::uint32_t> words_;
    };
}  // namespace gc::world
