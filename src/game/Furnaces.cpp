#include "Furnaces.hpp"

#include <algorithm>
#include <variant>

#include "world/item/Items.hpp"
#include "world/item/Recipes.hpp"

namespace gc::game {
    namespace {
        using world::Furnace;
        using world::ItemStack;

        // що вийде з того, що лежить у печі; nullptr, якщо плавити нічого або нікуди класти
        const world::Recipe* recipeFor(const Furnace& furnace) {
            const auto& input = furnace.slots[Furnace::INPUT];
            const auto& output = furnace.slots[Furnace::OUTPUT];
            const auto* recipe = input.empty() ? nullptr : world::recipes().smelting(input.id);
            if (!recipe || output.empty()) {
                return recipe;
            }
            const bool fits = output.id == recipe->output &&
                              output.count + recipe->count <= world::items().maxStack(output.id);
            return fits ? recipe : nullptr;
        }

        int burnTime(const Furnace& furnace) {
            const auto& fuel = furnace.slots[Furnace::FUEL];
            return fuel.empty() ? 0 : world::items().burnTime(fuel.id);
        }

        bool isIdle(const Furnace& furnace) {
            return furnace.burnLeft == 0 && furnace.cooked == 0 && (!recipeFor(furnace) || burnTime(furnace) == 0);
        }

        void takeOne(ItemStack& stack) {
            stack.count -= 1;
            if (stack.empty()) {
                stack = {};
            }
        }

        // один тік роботи
        void work(Furnace& furnace) {
            if (furnace.burnLeft > 0) {
                furnace.burnLeft -= 1;
            }
            const auto* recipe = recipeFor(furnace);
            if (const int time = burnTime(furnace); furnace.burnLeft == 0 && recipe && time > 0) {
                furnace.burnLeft = furnace.burnTotal = time;  // підкидаємо паливо
                takeOne(furnace.slots[Furnace::FUEL]);
            }
            if (furnace.burnLeft == 0) {
                furnace.burnTotal = 0;
                furnace.cooked = std::max(0, furnace.cooked - 2);  // згасла: недороблене холоне
                return;
            }
            if (!recipe) {
                furnace.cooked = 0;
                return;
            }
            furnace.cooked += 1;
            if (furnace.cooked < Furnaces::COOK_TIME) {
                return;
            }
            furnace.cooked = 0;
            auto& output = furnace.slots[Furnace::OUTPUT];
            if (output.empty()) {
                output = {.id = recipe->output, .stackId = world::nextStackId()};
            }
            output.count = static_cast<std::uint8_t>(output.count + recipe->count);
            takeOne(furnace.slots[Furnace::INPUT]);
        }

        // піч, що горить, це окремий вид блока: він світиться
        void showFire(world::BlockStorage& blocks, core::BlockPos at, bool lit) {
            const auto& types = blocks.types();
            const auto* block = types.find(blocks.getBlock(at.x, at.y, at.z));
            const auto* smelter = block ? types.get<world::Smelter>(*block) : nullptr;
            const auto* wanted = smelter ? types.find(lit ? smelter->hot : smelter->cold) : nullptr;
            if (wanted && wanted->type != block->type) {
                blocks.setBlock(at.x, at.y, at.z, types.sameState(*block, *wanted));
            }
        }

        // false: печі вже немає або їй нічого робити
        bool step(world::BlockStorage& blocks, core::BlockPos at) {
            const auto* entity = blocks.entity(at.x, at.y, at.z);
            const auto* seen = entity ? std::get_if<Furnace>(entity) : nullptr;
            if (!seen || isIdle(*seen)) {
                return false;  // не чіпаємо, щоб чанк не записувався на диск дарма
            }
            auto& furnace = std::get<Furnace>(*blocks.editEntity(at.x, at.y, at.z));
            const bool wasLit = furnace.burnLeft > 0;
            work(furnace);
            const bool lit = furnace.burnLeft > 0;
            if (lit != wasLit) {
                showFire(blocks, at, lit);
            }
            return true;
        }
    }  // namespace

    void Furnaces::wake(core::BlockPos at) {
        if (!std::ranges::contains(awake_, at)) {
            awake_.push_back(at);
        }
    }

    void Furnaces::tick(world::BlockStorage& blocks) {
        // у щойно завантаженому чанку могли лишитися недогорілі печі
        for (const auto& [cx, cz] : blocks.takeLoaded()) {
            const auto* chunk = blocks.chunk(cx, cz);
            if (!chunk) {
                continue;
            }
            for (const auto& [cell, entity] : chunk->entities()) {
                const auto* furnace = std::get_if<Furnace>(&entity);
                if (furnace && !isIdle(*furnace)) {
                    const auto local = world::Chunk::positionOf(cell);
                    wake({cx * world::Chunk::SIZE + local.x, local.y, cz * world::Chunk::SIZE + local.z});
                }
            }
        }
        std::erase_if(awake_, [&blocks](core::BlockPos at) { return !step(blocks, at); });
    }
}  // namespace gc::game