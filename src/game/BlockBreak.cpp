#include "BlockBreak.hpp"

#include <random>
#include "Beds.hpp"
#include "Containers.hpp"
#include "Doors.hpp"
#include "Farming.hpp"
#include "Fences.hpp"
#include "Frames.hpp"
#include "world/BlockEntity.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"
#include "Torches.hpp"
#include "Stairs.hpp"
#include "Portals.hpp"
namespace gc::game {
    namespace {
        // чи впаде блок, якщо під ним стане порожньо; у дверей на підлозі стоїть нижня половина
        bool needsFloor(const world::BlockRegistry& types, const world::Block& block) {
            const bool isDoor = types.has<world::Door>(block) && !types.isOn(block, "upper_block_bit");
            return isDoor || types.has<world::NeedsGround>(block);
        }

        bool remove(World& world, core::BlockPos at, bool collapsed) {
            auto& blocks = world.blocks();
            const auto [x, y, z] = at;
            const auto removed = blocks.getBlock(x, y, z);
            const auto other = otherHalf(blocks, x, y, z);
            const auto otherBed = otherBedHalf(blocks, at);
            if (const auto* entity = blocks.entity(x, y, z)) {
                for (const auto& stack : world::slotsOf(*entity)) {
                    popItem(world, at, stack);
                }
                splitChest(blocks, at);
            }
            if (!blocks.setBlock(x, y, z, world::airBlock())) {
                return false;
            }
            updateStairs(blocks, at);
            updateFences(blocks, at);
            breakPortals(world, at);
            world.events().push_back(BlockBroken{.at = at, .block = removed, .collapsed = collapsed});
            if (other) {
                blocks.setBlock(x, *other, z, world::airBlock());
            }
            if (otherBed) {
                blocks.setBlock(otherBed->x, otherBed->y, otherBed->z, world::airBlock());
            }
            // хто б не зламав підлогу, те, що на ній стояло, випадає предметом
            const core::BlockPos above{x, y + 1, z};
            const auto hash = blocks.getBlock(above.x, above.y, above.z);
            const auto* block = blocks.types().find(hash);
            if (block && needsFloor(blocks.types(), *block)) {
                remove(world, above, true);
                dropLoot(world, above, hash);
            }
            for (const auto& frame : framesOn(blocks, at)) {
                const auto hanging = blocks.getBlock(frame.x, frame.y, frame.z);
                remove(world, frame, true);
                dropLoot(world, frame, hanging);
            }
            for (const auto& torch : torchesOn(blocks, at)) {
                washAway(world, torch);
            }
            return true;
        }
    }  // namespace

    void popItem(World& world, core::BlockPos at, const world::ItemStack& stack) {
        if (stack.empty()) {
            return;
        }
        world.commands().push(SpawnItem{.position = {.x = static_cast<float>(at.x) + 0.5f,
                                                     .y = static_cast<float>(at.y) + 0.25f,
                                                     .z = static_cast<float>(at.z) + 0.5f},
                                        .velocity = {.x = 0.f, .y = 2.f, .z = 0.f},  // трохи підскакує
                                        .item = {.id = stack.id, .count = stack.count, .damage = stack.damage, .map = stack.map}});
    }

    bool removeBlock(World& world, core::BlockPos at) {
        return remove(world, at, false);
    }
    bool isWashable(const world::BlockRegistry& types, const world::Block& block) {
        return types.has<world::NeedsGround>(block) || types.has<world::Torch>(block);
    }
    void washAway(World& world, core::BlockPos at) {
        const auto block = world.blocks().getBlock(at.x, at.y, at.z);
        if (remove(world, at, true)) {
            dropLoot(world, at, block);
        }
    }

    void dropLoot(World& world, core::BlockPos at, std::int32_t block, const world::Tool* tool) {
        const auto& types = world.blocks().types();
        const auto* state = types.find(block);
        if (!state) {
            return;
        }
        if (const auto* crop = types.get<world::Crop>(*state)) {
            const bool ripe = isRipe(*state);
            // у стиглої від 0 до 3 насінин, у молодої завжди одна
            const int seeds = ripe ? std::uniform_int_distribution{0, 3}(world.random()) : 1;
            popItem(world, at, {.id = world::itemId(crop->seeds), .count = static_cast<std::uint8_t>(seeds)});
            if (!ripe) {
                return;  // врожаю ще немає
            }
        }
        const auto* item = world::dropOf(types, *state, tool);
        const auto* rare = types.get<world::RareLoot>(*state);
        if (rare && std::bernoulli_distribution{rare->chance}(world.random())) {
            popItem(world, at, {.id = world::itemId(rare->item), .count = 1});
            return;
        }
        const auto* loot = types.get<world::Loot>(*state);
        std::bernoulli_distribution lucky{loot ? loot->chance : 1.f};
        if (item && lucky(world.random())) {
            popItem(world, at, {.id = item->id, .count = static_cast<std::uint8_t>(loot ? loot->count : 1)});
        }
    }

    std::optional<Digging> startDigging(const world::BlockStorage& blocks, core::BlockPos at, int face,
                                        const world::Tool* tool, std::uint64_t now) {
        const auto hash = blocks.getBlock(at.x, at.y, at.z);
        const auto* block = blocks.types().find(hash);
        const auto* mineable = block ? blocks.types().get<world::Mineable>(*block) : nullptr;
        if (!mineable) {
            return std::nullopt;
        }
        return Digging{.x = at.x,
                       .y = at.y,
                       .z = at.z,
                       .face = face,
                       .block = hash,
                       .started = now,
                       .ticks = digTicks(*mineable, tool)};
    }

    bool isDug(const world::BlockStorage& blocks, const Digging& digging, std::uint64_t now) {
        constexpr std::uint64_t TOLERANCE = 4;  // пакети приходять нерівно, пробачаємо 0.2 с
        return blocks.getBlock(digging.x, digging.y, digging.z) == digging.block &&
               now + TOLERANCE >= digging.started + static_cast<std::uint64_t>(digging.ticks);
    }
}  // namespace gc::game
