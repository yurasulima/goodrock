#pragma once

#include <cstdint>
#include <map>
#include <utility>
#include <vector>
#include <algorithm>
#include "BlockEntity.hpp"
#include "PalettedStorage.hpp"
#include "block/Blocks.hpp"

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

        // вода, у якій стоїть блок; повітря, якщо він сухий
        std::int32_t getLiquid(int x, int y, int z) const {
            const int fromBottom = y - MIN_Y;
            const auto it = liquids_.find(fromBottom / SIZE);
            return it == liquids_.end() ? airBlock() : it->second.get(x, fromBottom % SIZE, z);
        }

        void setLiquid(int x, int y, int z, std::int32_t liquid) {
            if (getLiquid(x, y, z) == liquid) {
                return;  // сухому кубу другий шар не потрібен
            }
            const int fromBottom = y - MIN_Y;
            const auto it = liquids_.try_emplace(fromBottom / SIZE, airBlock()).first;
            it->second.set(x, fromBottom % SIZE, z, liquid);
        }

        // другий шар є лише в тих кубів, де він потрібен; ключ: номер куба знизу
        const std::map<int, PalettedStorage>& liquids() const {
            return liquids_;
        }
        void setLiquids(int cube, PalettedStorage storage) {
            liquids_.insert_or_assign(cube, std::move(storage));
        }

        // номер блока в чанку: висота, x, z
        static std::uint32_t cellAt(int x, int y, int z) {
            return static_cast<std::uint32_t>((y - MIN_Y) << 8 | x << 4 | z);
        }

        struct Cell {
            int x, y, z;
        };
        static Cell positionOf(std::uint32_t cell) {
            const int number = static_cast<int>(cell);
            return {.x = number >> 4 & 15, .y = (number >> 8) + MIN_Y, .z = number & 15};
        }

        // nullptr, якщо в цьому блоці нічого не зберігається.
        // Вказівник живе до наступного setEntity чи removeEntity
        const BlockEntity* entity(int x, int y, int z) const {
            const auto cell = cellAt(x, y, z);
            const auto it = std::ranges::lower_bound(entities_, cell, {}, &PlacedBlockEntity::cell);
            return it != entities_.end() && it->cell == cell ? &it->entity : nullptr;
        }
        BlockEntity* entity(int x, int y, int z) {
            return const_cast<BlockEntity*>(std::as_const(*this).entity(x, y, z));
        }

        void setEntity(std::uint32_t cell, BlockEntity entity) {
            const auto it = std::ranges::lower_bound(entities_, cell, {}, &PlacedBlockEntity::cell);
            if (it != entities_.end() && it->cell == cell) {
                it->entity = std::move(entity);
            } else {
                entities_.insert(it, {cell, std::move(entity)});
            }
        }

        void removeEntity(std::uint32_t cell) {
            std::erase_if(entities_, [cell](const PlacedBlockEntity& placed) { return placed.cell == cell; });
        }

        const std::vector<PlacedBlockEntity>& entities() const {
            return entities_;
        }
    private:
        std::vector<PalettedStorage> subChunks_;  // знизу вгору
        std::map<int, PalettedStorage> liquids_;
        std::vector<PlacedBlockEntity> entities_;  // за зростанням cell
    };
}  // namespace gc::world
