#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <string_view>

#include "core/Types.hpp"
#include "world/BlockStorage.hpp"
#include "world/block/BlockRegistry.hpp"

namespace gc::game {
    struct Placement {
        int face;        // грань сусіда: 0 низ, 1 верх, 2 північ, 3 південь, 4 захід, 5 схід
        bool upperHalf;  // клацнув у верхню половину грані
        float yaw;       // куди дивиться, у градусах; 0: на південь
    };

    // сусід із кожного боку: низ, верх, північ, південь, захід, схід
    inline constexpr std::array<core::BlockPos, 6> SIDES{
            {{0, -1, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, 1}, {-1, 0, 0}, {1, 0, 0}}};


    // клацнули по стелі або по верхній половині стіни: люк, сходинки й полублок стануть угорі клітинки
    inline bool takesUpperHalf(const Placement& how) {
        return how.face == 0 || (how.face != 1 && how.upperHalf);
    }


    // чверть кола, у яку дивиться гравець: 0 південь, 1 захід, 2 північ, 3 схід
    inline int quarterOf(float yaw) {
        const auto quarter = static_cast<int>(std::lround(std::remainder(yaw, 360.f) / 90.f));  // -2..2
        return (quarter + 4) % 4;
    }

    // повітря й вода: до них не чіпляють, зате на їхнє місце можна ставити
    inline bool isReplaceable(const world::BlockStorage& blocks, int x, int y, int z) {
        const auto* block = blocks.types().find(blocks.getBlock(x, y, z));
        return block && blocks.types().has<world::Replaceable>(*block);
    }

    // який саме стан поставити; двері складніші, вони в Doors.hpp
    inline std::int32_t placedState(const world::BlockRegistry& types, std::int32_t block, const Placement& how) {
        const auto* state = types.find(block);
        if (!state) {
            return block;
        }
        if (types.has<world::Pillar>(*state)) {
            static constexpr std::array<std::string_view, 6> AXES{"y", "y", "z", "z", "x", "x"};
            return types.with(*state, {{"pillar_axis", AXES.at(static_cast<std::size_t>(how.face))}});
        }
        if (types.has<world::Trapdoor>(*state)) {
            // петлі з дальнього від гравця боку; числа ванільні
            static constexpr std::array<std::int32_t, 4> DIRECTIONS{3, 0, 2, 1};  // південь, захід, північ, схід
            const auto direction = DIRECTIONS.at(static_cast<std::size_t>(quarterOf(how.yaw)));
            return types.with(*state, {{"direction", direction}, {"upside_down_bit", takesUpperHalf(how)}});
        }

        if (types.has<world::Stairs>(*state)) {
            // піднімаються туди, куди дивиться гравець; числа ванільні
            static constexpr std::array<std::int32_t, 4> DIRECTIONS{2, 1, 3, 0};  // південь, захід, північ, схід
            const auto direction = DIRECTIONS.at(static_cast<std::size_t>(quarterOf(how.yaw)));


            return types.with(*state, {{"weirdo_direction", direction}, {"upside_down_bit", takesUpperHalf(how)}});
        }

        if (types.has<world::Slab>(*state)) {
            const std::string_view half = takesUpperHalf(how) ? "top" : "bottom";
            return types.with(*state, {{"minecraft:vertical_half", half}});
        }

        if (types.has<world::FacesPlayer>(*state)) {
            // гравець дивиться на південь: блок лицем на північ
            static constexpr std::array<std::string_view, 4> FACING{"north", "east", "south", "west"};
            const auto facing = FACING.at(static_cast<std::size_t>(quarterOf(how.yaw)));
            return types.with(*state, {{"minecraft:cardinal_direction", facing}});
        }
        if (types.has<world::FenceGate>(*state)) {
            // хвіртка дивиться туди ж, куди й гравець
            static constexpr std::array<std::string_view, 4> FACING{"south", "west", "north", "east"};
            const auto facing = FACING.at(static_cast<std::size_t>(quarterOf(how.yaw)));
            return types.with(*state, {{"minecraft:cardinal_direction", facing}});
        }
        if (types.has<world::Displays>(*state)) {
            return types.with(*state, {{"facing_direction", static_cast<std::int32_t>(how.face)}});  // спиною до стіни
        }
        if (types.has<world::Torch>(*state)) {
            // клацнули по східній грані: опора на захід від факела
            static constexpr std::array<std::string_view, 6> SUPPORTS{"unknown", "top", "south", "north", "east", "west"};
            return types.with(*state, {{"torch_facing_direction", SUPPORTS.at(static_cast<std::size_t>(how.face))}});
        }
        if (types.has<world::Leaves>(*state)) {
            return types.with(*state, {{"persistent_bit", true}});  // поставлене гравцем не опадає
        }
        return block;  // цьому блоку байдуже, як його ставлять
    }
}  // namespace gc::game
