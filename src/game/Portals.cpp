#include "Portals.hpp"

#include <optional>
#include <string_view>
#include <vector>

#include "Placement.hpp"
#include "world/block/Blocks.hpp"

namespace gc::game {
    namespace {
        constexpr int MIN_WIDTH = 2;
        constexpr int MIN_HEIGHT = 3;
        constexpr int MAX_SIZE = 21;

        // порожнина рамки; side це крок на один блок уздовж неї
        struct Opening {
            core::BlockPos corner;  // нижній кут
            core::BlockPos side;
            int width = 0;
            int height = 0;

            core::BlockPos at(int along, int up) const {
                return {corner.x + side.x * along, corner.y + up, corner.z + side.z * along};
            }
        };

        std::optional<Opening> findOpening(const world::BlockStorage& blocks, core::BlockPos inside,
                                           core::BlockPos side) {
            const auto isAir = [&](core::BlockPos at) {
                return blocks.getBlock(at.x, at.y, at.z) == world::airBlock();
            };
            const auto isFrame = [&](core::BlockPos at) {
                return blocks.getBlock(at.x, at.y, at.z) == world::blocks::OBSIDIAN.hash;
            };

            Opening opening{.corner = inside, .side = side};
            for (int i = 0; i < MAX_SIZE && isAir(opening.at(0, -1)); ++i) {
                opening.corner = opening.at(0, -1);
            }
            for (int i = 0; i < MAX_SIZE && isAir(opening.at(-1, 0)); ++i) {
                opening.corner = opening.at(-1, 0);
            }
            while (opening.width <= MAX_SIZE && isAir(opening.at(opening.width, 0))) {
                ++opening.width;
            }
            while (opening.height <= MAX_SIZE && isAir(opening.at(0, opening.height))) {
                ++opening.height;
            }
            if (opening.width < MIN_WIDTH || opening.width > MAX_SIZE || opening.height < MIN_HEIGHT ||
                opening.height > MAX_SIZE) {
                return std::nullopt;
            }

            for (int along = 0; along < opening.width; ++along) {
                if (!isFrame(opening.at(along, -1)) || !isFrame(opening.at(along, opening.height))) {
                    return std::nullopt;
                }
                for (int up = 0; up < opening.height; ++up) {
                    if (!isAir(opening.at(along, up))) {
                        return std::nullopt;
                    }
                }
            }
            for (int up = 0; up < opening.height; ++up) {
                if (!isFrame(opening.at(-1, up)) || !isFrame(opening.at(opening.width, up))) {
                    return std::nullopt;
                }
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
        const bool alongX = findOpening(blocks, inside, {1, 0, 0}).has_value();
        const auto opening = findOpening(blocks, inside, alongX ? core::BlockPos{1, 0, 0} : core::BlockPos{0, 0, 1});
        if (!opening) {
            return false;
        }
        const auto portal =
                types.with(*types.find("minecraft:portal"), {{"portal_axis", std::string_view{alongX ? "x" : "z"}}});
        for (int along = 0; along < opening->width; ++along) {
            for (int up = 0; up < opening->height; ++up) {
                const auto at = opening->at(along, up);
                blocks.setBlock(at.x, at.y, at.z, portal);
            }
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
