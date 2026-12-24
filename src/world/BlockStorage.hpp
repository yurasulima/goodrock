#pragma once

#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

#include "Chunk.hpp"

namespace gc::world {
    struct BlockChange {
        int x, y, z;
        std::int32_t block;
    };

    class BlockStorage {
    public:
        // створює плоскі чанки в радіусі від (0, 0)
        explicit BlockStorage(int radius); 
        // тільки з послідовної фази
        void insert(int cx, int cz, const Chunk& chunk) {
            chunks_.try_emplace(key(cx, cz), chunk);
        }
        // поза чанками та по висоті 0..15 повертає повітря
        std::int32_t getBlock(int x, int y, int z) const;
        // false, якщо там немає чанка
        bool setBlock(int x, int y, int z, std::int32_t block);
        const Chunk* chunk(int cx, int cz) const {
            const auto it = chunks_.find(key(cx, cz));
            return it == chunks_.end() ? nullptr : &it->second;
        }
        // віддає зміни, накопичені з минулого виклику
        std::vector<BlockChange> takeChanges() { return std::exchange(changes_, {}); }
    private:
        static std::uint64_t key(int cx, int cz) {
            return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(cx)) << 32) | static_cast<std::uint32_t>(cz);
        }

        std::unordered_map<std::uint64_t, Chunk> chunks_;
        std::vector<BlockChange> changes_;
    };
}