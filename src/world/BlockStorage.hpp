#pragma once

#include <cstdint>
#include <unordered_map>

#include "Chunk.hpp"

namespace gc::world {
    class BlockStorage {
    public:
        // створює плоскі чанки в радіусі від (0, 0)
        explicit BlockStorage(int radius);

        // поза чанками та по висоті 0..15 повертає повітря
        std::int32_t getBlock(int x, int y, int z) const;
        // false, якщо там немає чанка
        bool setBlock(int x, int y, int z, std::int32_t block);
        const Chunk* chunk(int cx, int cz) const {
            const auto it = chunks_.find(key(cx, cz));
            return it == chunks_.end() ? nullptr : &it->second;
        }
    private:
        static std::uint64_t key(int cx, int cz) {
            return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(cx)) << 32) | static_cast<std::uint32_t>(cz);
        }

        std::unordered_map<std::uint64_t, Chunk> chunks_;
    };
}