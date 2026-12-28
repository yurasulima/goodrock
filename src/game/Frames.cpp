#include "Frames.hpp"

#include <cstddef>
#include <cstdint>
#include <variant>

#include "BlockBreak.hpp"
#include "Placement.hpp"
#include "world/BlockEntity.hpp"

namespace gc::game {
    namespace {
        // Ставимо ту саму рамку ще раз, щоб клієнти отримали її нові дані.
        // З мапою вона без країв, на весь блок
        void refresh(World& world, core::BlockPos at, bool withMap) {
            auto& blocks = world.blocks();
            const auto* block = blocks.types().find(blocks.getBlock(at.x, at.y, at.z));
            blocks.setBlock(at.x, at.y, at.z, blocks.types().with(*block, {{"item_frame_map_bit", withMap}}));
        }
    }  // namespace

    bool canHang(const world::BlockStorage& blocks, core::BlockPos at, int face) {
        const auto& side = SIDES.at(static_cast<std::size_t>(face));
        return blocks.isSolid(at.x - side.x, at.y - side.y, at.z - side.z);
    }

    std::vector<core::BlockPos> framesOn(const world::BlockStorage& blocks, core::BlockPos wall) {
        std::vector<core::BlockPos> frames;
        const auto& types = blocks.types();
        for (std::size_t face = 0; face < SIDES.size(); ++face) {
            const core::BlockPos at{wall.x + SIDES[face].x, wall.y + SIDES[face].y, wall.z + SIDES[face].z};
            const auto* block = types.find(blocks.getBlock(at.x, at.y, at.z));
            if (block && types.has<world::Displays>(*block) &&
                types.with(*block, {{"facing_direction", static_cast<std::int32_t>(face)}}) == block->hash) {
                frames.push_back(at);
            }
        }
        return frames;
    }

    std::optional<UseOutcome> useFrame(World& world, const BlockUse& use) {
        auto& blocks = world.blocks();
        const auto [x, y, z] = use.at;
        const auto* entity = blocks.entity(x, y, z);
        // навпочіпки з предметом: гравець хоче поставити блок поруч
        if (!entity || !std::holds_alternative<world::ItemFrame>(*entity) || (use.sneaking && use.item != 0)) {
            return std::nullopt;
        }
        if (use.repeated) {
            return UseOutcome{UseResult::DONE};  // інакше вставлений предмет одразу почав би крутитися
        }

        auto& frame = std::get<world::ItemFrame>(*blocks.editEntity(x, y, z));
        auto& stack = frame.slots[0];
        auto result = UseResult::DONE;
        if (!stack.empty()) {
            frame.turns = (frame.turns + (stack.map != 0 ? 2 : 1)) % 8;  // мапа лягає лише рівно
        } else if (use.item != 0) {
            stack = {.id = use.item, .count = 1, .stackId = world::nextStackId(), .damage = use.damage, .map = use.map};
            frame.turns = 0;
            result = UseResult::ITEM_SPENT;
        }
        refresh(world, use.at, stack.map != 0);
        world.events().push_back(SoundMade{.at = use.at, .sound = Sound::FART, .block = blocks.getBlock(x, y, z)});
        return UseOutcome{result};
    }

    bool emptyFrame(World& world, core::BlockPos at, bool drop) {
        auto& blocks = world.blocks();
        const auto* entity = blocks.entity(at.x, at.y, at.z);
        const auto* found = entity ? std::get_if<world::ItemFrame>(entity) : nullptr;
        if (!found || found->slots[0].empty()) {
            return false;
        }
        if (drop) {
            popItem(world, at, found->slots[0]);
        }
        std::get<world::ItemFrame>(*blocks.editEntity(at.x, at.y, at.z)) = {};
        refresh(world, at, false);
        return true;
    }
}  // namespace gc::game
