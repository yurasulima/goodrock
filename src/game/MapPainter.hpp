#pragma once

#include <cstdint>
#include <optional>
#include <random>
#include <unordered_map>

#include "Maps.hpp"
#include "world/BlockStorage.hpp"
#include "world/block/MapColors.hpp"

namespace gc::game {
    // Малює місцевість на мапах. Одна точка це один блок, квадрат 16×16 точок це один чанк
    class MapPainter {
    public:
        // нова порожня мапа місцевості, у яку потрапляє це місце; віддає її номер
        static std::int64_t create(Maps& maps, int x, int z, std::mt19937& random);

        // Домальовує кілька чанків мапи, яку тримає гравець, що стоїть у (x, z). Викликати щотіка:
        // tick каже, до яких чанків дійшла черга. Мапи з картинками не чіпає
        void paint(const world::BlockStorage& blocks, Maps& maps, std::int64_t map, int x, int z, std::uint64_t tick);

    private:
        // найвищий видимий блок стовпця
        struct Surface {
            int y;
            world::MapColor color;
            int water;  // скільки над дном води; 0, якщо це не вода
        };
        struct Look {
            std::optional<world::MapColor> color;
            bool water;
        };

        void paintChunk(const world::BlockStorage& blocks, Maps& maps, std::int64_t map, int cx, int cz);
        std::optional<Surface> surface(const world::BlockStorage& blocks, const world::Chunk& chunk, int x, int z);
        const Look& lookOf(const world::BlockRegistry& types, std::int32_t block);

        std::unordered_map<std::int32_t, Look> looks_;  // щоб не шукати колір за назвою щоразу
    };
}  // namespace gc::game
