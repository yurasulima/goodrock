#include "Fences.hpp"

#include <array>
#include <cstdint>
#include <string_view>

namespace gc::game {
    namespace {
        using core::BlockPos;

        struct Side {
            std::string_view key;
            int x, z;
            int back;  // weirdo_direction сходинок, що стоять із цього боку й повернуті до паркана високою спиною
        };
        constexpr std::array<Side, 4> CONNECTIONS{{{"minecraft:connection_east", 1, 0, 1},
                                                   {"minecraft:connection_west", -1, 0, 0},
                                                   {"minecraft:connection_south", 0, 1, 3},
                                                   {"minecraft:connection_north", 0, -1, 2}}};

        bool connects(const world::BlockRegistry& types, const world::Block* other, const Side& side) {
            if (!other) {
                return false;
            }
            if (types.has<world::Fence>(*other)) {
                return true;
            }
            if (types.has<world::FenceGate>(*other)) {
                // чіпляється до країв стулки, а не до проходу
                return gateAlongX(types, *other) == (side.x != 0);
            }
            if (types.has<world::Stairs>(*other)) {
                const int corner = types.valueOf(*other, "minecraft:corner");
                const bool cut = corner == 3 || corner == 4;  // зовнішній кут: спина зрізана
                return !cut && types.valueOf(*other, "weirdo_direction") == side.back;
            }
            // решта твердих, крім тих, що не займають усю клітинку
            return other->solid && !types.has<world::Leaves>(*other) && !types.has<world::Slab>(*other) &&
                   !types.has<world::Door>(*other) && !types.has<world::Trapdoor>(*other) &&
                   !types.has<world::NeedsGround>(*other) && !types.has<world::Pairs>(*other) &&
                   !types.has<world::HoldsPersonal>(*other);
        }

        void updateFence(world::BlockStorage& blocks, BlockPos at) {
            const auto& types = blocks.types();
            const auto* fence = types.find(blocks.getBlock(at.x, at.y, at.z));
            if (!fence || !types.has<world::Fence>(*fence)) {
                return;
            }
            const auto* changed = fence;
            for (const auto& side : CONNECTIONS) {
                const auto* other = types.find(blocks.getBlock(at.x + side.x, at.y, at.z + side.z));
                changed = types.find(types.with(*changed, {{side.key, connects(types, other, side)}}));
            }
            if (changed != fence) {
                blocks.setBlock(at.x, at.y, at.z, changed->hash);
            }
        }
    }  // namespace

    bool gateAlongX(const world::BlockRegistry& types, const world::Block& gate) {
        // 0 південь, 1 захід, 2 північ, 3 схід: стулка стоїть упоперек погляду
        return types.valueOf(gate, "minecraft:cardinal_direction") % 2 == 0;
    }

    void updateFences(world::BlockStorage& blocks, BlockPos at) {
        updateFence(blocks, at);
        for (const auto& side : CONNECTIONS) {
            updateFence(blocks, {at.x + side.x, at.y, at.z + side.z});
        }
    }

}  // namespace gc::game