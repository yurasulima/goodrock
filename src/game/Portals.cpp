#include "Portals.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <ranges>
#include <set>
#include <string_view>
#include <utility>
#include <vector>

#include "Placement.hpp"
#include "world/block/Blocks.hpp"

namespace gc::game {
    namespace {
        constexpr std::size_t MAX_CELLS = 4096;  // більше не шукаємо: рамка, мабуть, десь дірява

        // клітинки всередині рамки: зсув від початкової вздовж side і вгору
        using Opening = std::set<std::pair<int, int>>;

        core::BlockPos cellAt(core::BlockPos from, core::BlockPos side, int along, int up) {
            return {from.x + side.x * along, from.y + up, from.z + side.z * along};
        }

        // ванільна рамка: прямокутник від 2x3 до 21x21
        bool isVanilla(const Opening& opening) {
            // set упорядкований за along, тож крайні стовпчики стоять на кінцях
            const auto width = static_cast<std::size_t>(opening.rbegin()->first - opening.begin()->first + 1);
            const auto [lowest, highest] = std::ranges::minmax(opening | std::views::values);
            const auto height = static_cast<std::size_t>(highest - lowest + 1);
            const bool isRectangle = opening.size() == width * height;  // без виступів і стовпів усередині
            return isRectangle && width >= 2 && width <= 21 && height >= 3 && height <= 21;
        }

        // Розтікається повітрям у площині рамки, доки з усіх боків не впреться в обсидіан.
        // nullopt, якщо впирається в щось інше або витікає назовні,
        // або якщо рамка не ванільна, а anyShape цього не дозволяє
        std::optional<Opening> findOpening(const world::BlockStorage& blocks, core::BlockPos inside,
                                           core::BlockPos side, bool anyShape) {
            Opening opening{{0, 0}};
            std::vector<std::pair<int, int>> queue{{0, 0}};
            while (!queue.empty()) {
                const auto [along, up] = queue.back();
                queue.pop_back();
                for (const auto& next : {std::pair{along + 1, up}, std::pair{along - 1, up}, std::pair{along, up + 1},
                                         std::pair{along, up - 1}}) {
                    const auto at = cellAt(inside, side, next.first, next.second);
                    const auto block = blocks.getBlock(at.x, at.y, at.z);
                    if (block == world::blocks::OBSIDIAN.hash) {
                        continue;
                    }
                    if (block != world::airBlock()) {
                        return std::nullopt;
                    }
                    if (opening.insert(next).second) {
                        queue.push_back(next);
                    }
                }
                if (opening.size() > MAX_CELLS) {
                    return std::nullopt;
                }
            }
            if (!anyShape && !isVanilla(opening)) {
                return std::nullopt;
            }
            return opening;
        }

        // стан порталу в цій клітинці; nullptr, якщо там не портал
        const world::Block* portalAt(const world::BlockStorage& blocks, core::BlockPos at) {
            const auto* block = blocks.types().find(blocks.getBlock(at.x, at.y, at.z));
            return block && blocks.types().has<world::Portal>(*block) ? block : nullptr;
        }
    }  // namespace

    bool lightPortal(World& world, core::BlockPos inside) {
        auto& blocks = world.blocks();
        const auto& types = blocks.types();
        if (blocks.getBlock(inside.x, inside.y, inside.z) != world::airBlock()) {
            return false;
        }
        const bool anyShape = world.anyPortalShape();
        const bool alongX = findOpening(blocks, inside, {1, 0, 0}, anyShape).has_value();
        const core::BlockPos side = alongX ? core::BlockPos{1, 0, 0} : core::BlockPos{0, 0, 1};
        const auto opening = findOpening(blocks, inside, side, anyShape);
        if (!opening) {
            return false;
        }
        const auto portal =
                types.with(*types.find("minecraft:portal"), {{"portal_axis", std::string_view{alongX ? "x" : "z"}}});
        for (const auto& [along, up] : *opening) {
            const auto at = cellAt(inside, side, along, up);
            blocks.setBlock(at.x, at.y, at.z, portal);
        }
        return true;
    }

    void breakPortals(World& world, core::BlockPos removed) {
        auto& blocks = world.blocks();
        for (const auto& first : SIDES) {
            const core::BlockPos start{removed.x + first.x, removed.y + first.y, removed.z + first.z};
            const auto* portal = portalAt(blocks, start);
            if (!portal) {
                continue;
            }
            const auto hash = portal->hash;
            // портал плаский: блок перед ним чи за ним його не тримає
            const bool alongX = blocks.types().propertyValue(*portal, "portal_axis") == "x";
            const auto inPlane = [&](core::BlockPos side) { return alongX ? side.z == 0 : side.x == 0; };
            if (!inPlane(first)) {
                continue;
            }

            world.events().push_back(BlockBroken{.at = start, .block = hash, .collapsed = true});
            blocks.setBlock(start.x, start.y, start.z, world::airBlock());
            std::vector<core::BlockPos> queue{start};
            while (!queue.empty()) {
                const auto at = queue.back();
                queue.pop_back();
                for (const auto& side : SIDES) {
                    const core::BlockPos next{at.x + side.x, at.y + side.y, at.z + side.z};
                    if (inPlane(side) && blocks.getBlock(next.x, next.y, next.z) == hash) {
                        blocks.setBlock(next.x, next.y, next.z, world::airBlock());
                        queue.push_back(next);
                    }
                }
            }
        }
    }
}  // namespace gc::game
