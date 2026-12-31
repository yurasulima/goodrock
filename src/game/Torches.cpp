#include "Torches.hpp"

#include <cstddef>

#include "Placement.hpp"

namespace gc::game {
    namespace {
        // чи має блок цілу грань, на якій стоятиме або висітиме факел
        bool holdsTorch(const world::BlockStorage& blocks, core::BlockPos at, int face) {
            const auto& types = blocks.types();
            const auto* block = types.find(blocks.getBlock(at.x, at.y, at.z));
            if (!block || !block->solid) {
                return false;
            }
            const bool onTop = face == 1;
            if (types.has<world::Slab>(*block)) {
                return onTop && types.valueOf(*block, "minecraft:vertical_half") == 1;
            }
            if (types.has<world::Stairs>(*block)) {
                return onTop && types.isOn(*block, "upside_down_bit");
            }
            if (types.has<world::Fence>(*block) || types.has<world::Wall>(*block) || types.has<world::Pane>(*block)) {
                return onTop;
            }
            return !types.has<world::Leaves>(*block) && !types.has<world::FenceGate>(*block) &&
                   !types.has<world::Door>(*block) && !types.has<world::Trapdoor>(*block) &&
                   !types.has<world::NeedsGround>(*block);
        }
    }  // namespace

    std::optional<int> torchFace(const world::BlockStorage& blocks, core::BlockPos at, int clicked) {
        const auto* here = blocks.types().find(blocks.getBlock(at.x, at.y, at.z));
        if (here && blocks.types().has<world::Liquid>(*here)) {
            return std::nullopt;  // у воді факел не горить
        }
        // опора на південь, захід, північ, схід, знизу
        for (const int face : {clicked, 2, 5, 3, 4, 1}) {
            const auto side = SIDES.at(static_cast<std::size_t>(face));
            if (face != 0 && holdsTorch(blocks, {at.x - side.x, at.y - side.y, at.z - side.z}, face)) {
                return face;
            }
        }
        return std::nullopt;
    }

    std::vector<core::BlockPos> torchesOn(const world::BlockStorage& blocks, core::BlockPos support) {
        std::vector<core::BlockPos> torches;
        const auto& types = blocks.types();
        for (int face = 1; face < 6; ++face) {  // зі стелі факели не звисають
            const auto side = SIDES.at(static_cast<std::size_t>(face));
            const core::BlockPos at{support.x + side.x, support.y + side.y, support.z + side.z};
            const auto* block = types.find(blocks.getBlock(at.x, at.y, at.z));
            if (block && types.has<world::Torch>(*block) &&
                placedState(types, block->hash, {.face = face, .upperHalf = false, .yaw = 0.f}) == block->hash) {
                torches.push_back(at);
            }
        }
        return torches;
    }
}  // namespace gc::game
