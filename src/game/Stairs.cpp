#include "Stairs.hpp"

#include <array>
#include <cstddef>
#include <optional>
#include <string_view>

namespace gc::game {
    namespace {
        using core::BlockPos;

        // Напрямки в порядку weirdo_direction: схід, захід, південь, північ.
        // Протилежні стоять парами, тому d ^ 1 це розворот
        constexpr std::array<BlockPos, 4> STEP{{{1, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}}};
        constexpr std::array<int, 4> LEFT{3, 2, 0, 1};

        struct Stair {
            int direction;  // куди піднімаються
            bool upsideDown;

            bool operator==(const Stair&) const = default;
        };

        std::optional<Stair> stairAt(const world::BlockStorage& blocks, BlockPos at) {
            const auto& types = blocks.types();
            const auto* block = types.find(blocks.getBlock(at.x, at.y, at.z));
            if (!block || !types.has<world::Stairs>(*block)) {
                return std::nullopt;
            }
            return Stair{.direction = types.valueOf(*block, "weirdo_direction"),
                         .upsideDown = types.isOn(*block, "upside_down_bit")};
        }

        std::string_view cornerOf(const world::BlockStorage& blocks, BlockPos at, const Stair& self) {
            const auto neighbour = [&](int direction) {
                const auto& step = STEP[static_cast<std::size_t>(direction)];
                return stairAt(blocks, {at.x + step.x, at.y, at.z + step.z});
            };
            const int left = LEFT[static_cast<std::size_t>(self.direction)];
            const int right = left ^ 1;
            // сусід стоїть боком до нас і не догори дриґом відносно нас
            const auto turned = [&](const std::optional<Stair>& other) {
                return other && other->upsideDown == self.upsideDown &&
                       (other->direction == left || other->direction == right);
            };

            // Якщо збоку, де мав би бути виріз чи виступ, ряд іде далі, він лишається рівним
            const auto front = neighbour(self.direction);
            if (turned(front) && neighbour(front->direction ^ 1) != self) {
                return front->direction == left ? "outer_left" : "outer_right";
            }
            const auto back = neighbour(self.direction ^ 1);
            if (turned(back) && neighbour(back->direction) != self) {
                return back->direction == left ? "inner_left" : "inner_right";
            }
            return "none";
        }

        void updateCorner(world::BlockStorage& blocks, BlockPos at) {
            const auto self = stairAt(blocks, at);
            if (!self) {
                return;
            }
            const auto* block = blocks.types().find(blocks.getBlock(at.x, at.y, at.z));
            const auto changed = blocks.types().with(*block, {{"minecraft:corner", cornerOf(blocks, at, *self)}});
            if (changed != block->hash) {
                blocks.setBlock(at.x, at.y, at.z, changed);
            }
        }
    }  // namespace

    void updateStairs(world::BlockStorage& blocks, BlockPos at) {
        updateCorner(blocks, at);
        for (const auto& step : STEP) {
            updateCorner(blocks, {at.x + step.x, at.y, at.z + step.z});
        }
    }
}  // namespace gc::game