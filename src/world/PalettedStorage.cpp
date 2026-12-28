#include "PalettedStorage.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <cstddef>
namespace gc::world {
    namespace {
        // найменший дозволений розмір, у який влазить такий номер
        int bitsFor(int index) {
            for (const int bits : {1, 2, 3, 4, 5, 6, 8}) {
                if (index < (1 << bits)) {
                    return bits;
                }
            }
            return 16;
        }
    }  // namespace

    PalettedStorage::PalettedStorage(std::int32_t fill) : palette_{fill} {}

    PalettedStorage::PalettedStorage(int bits, std::vector<std::int32_t> palette, std::vector<std::uint32_t> words)
        : bits_{bits}, palette_{std::move(palette)}, words_{std::move(words)} {
        if (palette_.empty() || static_cast<int>(words_.size()) != wordCount(bits_)) {
            throw std::runtime_error("зіпсований шар чанка");
        }
        for (int cell = 0; cell < VOLUME; ++cell) {
            if (indexAt(cell) >= static_cast<int>(palette_.size())) {
                throw std::runtime_error("номер блока поза палітрою");
            }
        }
    }

    std::int32_t PalettedStorage::get(int x, int y, int z) const {
        return palette_[indexAt(cellAt(x, y, z))];
    }

    void PalettedStorage::set(int x, int y, int z, std::int32_t block) {
        const auto it = std::ranges::find(palette_, block);
        const int index = static_cast<int>(it - palette_.begin());
        if (it == palette_.end()) {
            palette_.push_back(block);
        }
        if (index >= (1 << bits_)) {
            resize(bitsFor(index));
        }
        setIndex(cellAt(x, y, z), index);
    }

    int PalettedStorage::wordCount(int bits) {
        if (bits == 0) {
            return 0;
        }
        if (bits < 0 || bits > 16 || bitsFor((1 << bits) - 1) != bits) {
            throw std::runtime_error("недозволений розмір номера");
        }
        const int perWord = 32 / bits;
        return (VOLUME + perWord - 1) / perWord;
    }

    int PalettedStorage::indexAt(int cell) const {
        if (bits_ == 0) {
            return 0;
        }
        const int perWord = 32 / bits_;
        const int shift = cell % perWord * bits_;
        const std::uint32_t mask = (1u << bits_) - 1;
        return static_cast<int>((words_[cell / perWord] >> shift) & mask);
    }

    void PalettedStorage::setIndex(int cell, int index) {
        if (bits_ == 0) {
            return;  // блок лише один, записувати нічого
        }
        const int perWord = 32 / bits_;
        const int shift = cell % perWord * bits_;
        const std::uint32_t mask = (1u << bits_) - 1;
        auto& word = words_[cell / perWord];
        word &= ~(mask << shift);                            // стерти старий номер
        word |= static_cast<std::uint32_t>(index) << shift;  // вписати новий
    }

    void PalettedStorage::resize(int bits) {
        const int oldBits = std::exchange(bits_, bits);
        const auto oldWords = std::exchange(words_, std::vector<std::uint32_t>(wordCount(bits)));
        if (oldBits == 0) {
            return;  // куб був з одного блока, усі номери вже нулі
        }

        // переписуємо номери підряд, без ділення на кожному
        const int oldPerWord = 32 / oldBits;
        const std::uint32_t oldMask = (1u << oldBits) - 1;
        std::size_t target = 0;  // слово, у яке зараз пишемо
        int shift = 0;           // і місце в ньому
        int cell = 0;
        for (std::uint32_t word : oldWords) {
            for (int i = 0; i < oldPerWord && cell < VOLUME; ++i, ++cell) {
                words_[target] |= (word & oldMask) << shift;
                word >>= oldBits;
                shift += bits;
                if (shift + bits > 32) {  // наступний номер сюди вже не влізе
                    shift = 0;
                    ++target;
                }
            }
        }
    }
}  // namespace gc::world
