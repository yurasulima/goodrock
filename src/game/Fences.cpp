#include "Fences.hpp"

#include <array>
#include <cstdint>
#include <string_view>
#include <type_traits>
namespace gc::game {
    namespace {
        using core::BlockPos;

        struct Side {
            std::string_view key;   // з'єднання паркана
            std::string_view wall;  // з'єднання кам'яного забору
            int x, z;
            int back;  // weirdo_direction сходинок, що стоять із цього боку й повернуті до паркана високою спиною
        };
        constexpr std::array<Side, 4> CONNECTIONS{
                {{"minecraft:connection_east", "wall_connection_type_east", 1, 0, 1},
                 {"minecraft:connection_west", "wall_connection_type_west", -1, 0, 0},
                 {"minecraft:connection_south", "wall_connection_type_south", 0, 1, 3},
                 {"minecraft:connection_north", "wall_connection_type_north", 0, -1, 2}}};

        // Kind: хто чіпляється, Fence, Wall чи Pane
        template <class Kind>
        bool connects(const world::BlockRegistry& types, const world::Block* other, const Side& side) {
            if (!other) {
                return false;
            }
            constexpr bool isPane = std::is_same_v<Kind, world::Pane>;
            constexpr bool isFence = std::is_same_v<Kind, world::Fence>;
            if (types.has<world::Fence>(*other)) {
                return isFence;
            }
            if (types.has<world::Wall>(*other) || types.has<world::Pane>(*other)) {
                return !isFence;  // панелі й кам'яні забори чіпляються одне до одного
            }
            if constexpr (isPane) {
                if (types.has<world::FenceGate>(*other)) {
                    return false;
                }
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
                       !types.has<world::HoldsPersonal>(*other) && !types.has<world::Bed>(*other);
        }

        const world::Block* neighbour(const world::BlockStorage& blocks, BlockPos at, const Side& side) {
            return blocks.types().find(blocks.getBlock(at.x + side.x, at.y, at.z + side.z));
        }

        // чи лежить блок above просто на з'єднанні забору з цього боку: тоді воно високе, без щілини під блоком
        bool covers(const world::BlockRegistry& types, const world::Block* above, const Side& side) {
            if (!above || !above->solid) {
                return false;
            }
            if (types.has<world::Wall>(*above)) {
                return types.valueOf(*above, side.wall) != 0;
            }
            if (types.has<world::Fence>(*above) || types.has<world::Pane>(*above)) {
                return types.isOn(*above, side.key);
            }
            if (types.has<world::FenceGate>(*above)) {
                return gateAlongX(types, *above) == (side.x != 0);
            }
            if (types.has<world::Slab>(*above)) {
                return types.valueOf(*above, "minecraft:vertical_half") == 0;
            }
            if (types.has<world::Trapdoor>(*above)) {
                return !types.isOn(*above, "upside_down_bit");
            }
            if (types.has<world::Stairs>(*above) && types.isOn(*above, "upside_down_bit")) {
                // перевернуті сходинки торкаються забору лише високою спиною; парні числа протилежні непарним
                return types.valueOf(*above, "weirdo_direction") == (side.back ^ 1);
            }
            return !types.has<world::Door>(*above);
        }

        // чи стоїть на заборі щось тонке, під що потрібен стовпчик
        bool needsPost(const world::BlockRegistry& types, const world::Block* above) {
            if (!above) {
                return false;
            }
            if (types.has<world::Wall>(*above)) {
                return types.isOn(*above, "wall_post_bit");
            }
            if (types.has<world::Torch>(*above)) {
                return types.with(*above, {{"torch_facing_direction", std::string_view{"top"}}}) == above->hash;
            }
            return types.has<world::Fence>(*above) || types.has<world::FenceGate>(*above) ||
                   types.has<world::HoldsText>(*above);
        }
        // Kind: Fence чи Pane, властивості в них однакові
        template <class Kind>
        const world::Block* joinedFence(const world::BlockStorage& blocks, BlockPos at, const world::Block* fence) {
            const auto& types = blocks.types();
            for (const auto& side : CONNECTIONS) {
                const bool joins = connects<Kind>(types, neighbour(blocks, at, side), side);
                fence = types.find(types.with(*fence, {{side.key, joins}}));
            }
            return fence;
        }

        const world::Block* joinedWall(const world::BlockStorage& blocks, BlockPos at, const world::Block* wall) {
            const auto& types = blocks.types();
            const auto* above = types.find(blocks.getBlock(at.x, at.y + 1, at.z));
            std::array<bool, CONNECTIONS.size()> joined{};
            for (std::size_t i = 0; i < CONNECTIONS.size(); ++i) {
                const auto& side = CONNECTIONS[i];
                joined[i] = connects<world::Wall>(types, neighbour(blocks, at, side), side);
                const std::string_view height = !joined[i] ? "none" : covers(types, above, side) ? "tall" : "short";
                wall = types.find(types.with(*wall, {{side.wall, height}}));
            }
            // рівний забір без стовпчика: з'єднаний лише зі сходом і заходом або лише з півднем і північчю
            const auto [east, west, south, north] = joined;
            const bool straight = east == west && south == north && east != south;
            return types.find(types.with(*wall, {{"wall_post_bit", !straight || needsPost(types, above)}}));
        }

        // хвіртка між кам'яними заборами трохи нижча
        const world::Block* loweredGate(const world::BlockStorage& blocks, BlockPos at, const world::Block* gate) {
            const auto& types = blocks.types();
            bool inWall = false;
            for (const auto& side : CONNECTIONS) {
                const auto* other = neighbour(blocks, at, side);
                inWall = inWall ||
                         (gateAlongX(types, *gate) == (side.x != 0) && other && types.has<world::Wall>(*other));
            }
            return types.find(types.with(*gate, {{"in_wall_bit", inWall}}));
        }

        // true, якщо блок змінився
        bool updateOne(world::BlockStorage& blocks, BlockPos at) {
            const auto& types = blocks.types();
            const auto* block = types.find(blocks.getBlock(at.x, at.y, at.z));
            if (!block) {
                return false;
            }
            const auto* changed = block;
            if (types.has<world::Fence>(*block)) {
                changed = joinedFence<world::Fence>(blocks, at, block);
            } else if (types.has<world::Pane>(*block)) {
                changed = joinedFence<world::Pane>(blocks, at, block);
            } else if (types.has<world::Wall>(*block)) {
                changed = joinedWall(blocks, at, block);
            } else if (types.has<world::FenceGate>(*block)) {
                changed = loweredGate(blocks, at, block);
            }
            return changed != block && blocks.setBlock(at.x, at.y, at.z, changed->hash);
        }

        // вигляд кам'яного забору залежить від блока над ним, тому йдемо вниз, доки щось змінюється
        void updateColumn(world::BlockStorage& blocks, BlockPos at) {
            updateOne(blocks, at);
            do {
                --at.y;
            } while (updateOne(blocks, at));
        }
    }  // namespace

    bool gateAlongX(const world::BlockRegistry& types, const world::Block& gate) {
        // 0 південь, 1 захід, 2 північ, 3 схід: стулка стоїть упоперек погляду
        return types.valueOf(gate, "minecraft:cardinal_direction") % 2 == 0;
    }

    void updateFences(world::BlockStorage& blocks, BlockPos at) {
        updateColumn(blocks, at);
        for (const auto& side : CONNECTIONS) {
            updateColumn(blocks, {at.x + side.x, at.y, at.z + side.z});
        }
    }

}  // namespace gc::game