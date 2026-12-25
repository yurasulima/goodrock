#include "Doors.hpp"

#include <array>
#include <string_view>

#include "Placement.hpp"

namespace gc::game {
    namespace {
        // повний міцний блок: на ньому стоять двері, до нього кріплять петлі
        bool isSturdy(const world::BlockStorage& blocks, int x, int y, int z) {
            const auto& types = blocks.types();
            const auto* block = types.find(blocks.getBlock(x, y, z));
            return block && block->solid && !types.has<world::Door>(*block) && !types.has<world::Trapdoor>(*block);
        }

        bool isDoor(const world::BlockStorage& blocks, int x, int y, int z) {
            const auto* block = blocks.types().find(blocks.getBlock(x, y, z));
            return block && blocks.types().has<world::Door>(*block);
        }

        // Петлі зазвичай ліворуч. Праворуч вони, якщо ліворуч уже є двері (вийдуть подвійні)
        // або якщо стіна праворуч надійніша
        bool hingeOnRight(const world::BlockStorage& blocks, int x, int y, int z, int quarter) {
            struct Side {
                int x, z;
            };
            static constexpr std::array<Side, 4> LEFT{{{1, 0}, {0, 1}, {-1, 0}, {0, -1}}};  // як у quarterOf
            const auto [dx, dz] = LEFT.at(static_cast<std::size_t>(quarter));

            const auto walls = [&](int side) {
                return int{isSturdy(blocks, x + dx * side, y, z + dz * side)} +
                       int{isSturdy(blocks, x + dx * side, y + 1, z + dz * side)};
            };
            const auto doors = [&](int side) {
                return isDoor(blocks, x + dx * side, y, z + dz * side) ||
                       isDoor(blocks, x + dx * side, y + 1, z + dz * side);
            };
            return (doors(1) && !doors(-1)) || walls(-1) > walls(1);
        }
    }  // namespace

    std::optional<int> otherHalf(const world::BlockStorage& blocks, int x, int y, int z) {
        const auto& types = blocks.types();
        const auto* half = types.find(blocks.getBlock(x, y, z));
        if (!half || !types.has<world::Door>(*half)) {
            return std::nullopt;
        }
        const bool upper = types.isOn(*half, "upper_block_bit");
        const int otherY = upper ? y - 1 : y + 1;
        const auto* other = types.find(blocks.getBlock(x, otherY, z));
        if (!other || other->type != half->type || types.isOn(*other, "upper_block_bit") == upper) {
            return std::nullopt;
        }
        return otherY;
    }

    bool placeDoor(world::BlockStorage& blocks, int x, int y, int z, const world::Block& door, float yaw) {
        const auto& types = blocks.types();
        if (!isReplaceable(blocks, x, y, z) || !isReplaceable(blocks, x, y + 1, z) || !isSturdy(blocks, x, y - 1, z)) {
            return false;
        }
        // двері повернуті на чверть від погляду; так прийнято у ванілі
        static constexpr std::array<std::string_view, 4> DIRECTIONS{"west", "north", "east", "south"};
        const int quarter = quarterOf(yaw);
        const auto direction = DIRECTIONS.at(static_cast<std::size_t>(quarter));
        const bool right = hingeOnRight(blocks, x, y, z, quarter);
        const auto half = [&](bool upper) {
            return types.with(door, {{"minecraft:cardinal_direction", direction},
                                     {"door_hinge_bit", right},
                                     {"open_bit", false},
                                     {"upper_block_bit", upper}});
        };
        // спершу верх: якщо він вище за світ, то нижню половину не чіпаємо
        return blocks.setBlock(x, y + 1, z, half(true)) && blocks.setBlock(x, y, z, half(false));
    }
}  // namespace gc::game
