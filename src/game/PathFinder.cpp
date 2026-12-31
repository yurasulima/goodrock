#include "PathFinder.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <optional>
#include <queue>
#include <unordered_map>
#include <utility>

#include "world/block/Blocks.hpp"

namespace gc::game {
    namespace {
        constexpr int MAX_VISITED = 400;  // бюджет одного пошуку: далі йдемо туди, де найближче
        constexpr int MAX_DROP = 3;       // глибше стрибати боляче
        constexpr float DIAGONAL = 1.414f;

        struct Node {
            core::BlockPos at;
            int parent;       // місце в списку вузлів; -1 у початку
            float cost;       // скільки вже пройшли
            bool done = false;
        };

        // унікальний номер блока поруч із початком пошуку
        std::uint32_t keyOf(core::BlockPos at, core::BlockPos origin) {
            const auto part = [](int value) { return static_cast<std::uint32_t>(value + 512) & 1023u; };
            return part(at.x - origin.x) << 20 | part(at.y - origin.y) << 10 | part(at.z - origin.z);
        }

        // найкоротший можливий шлях, якби не було жодної стіни
        float estimate(core::BlockPos from, core::BlockPos to) {
            const int dx = std::abs(from.x - to.x);
            const int dz = std::abs(from.z - to.z);
            return static_cast<float>(std::max(dx, dz)) + (DIAGONAL - 1.f) * static_cast<float>(std::min(dx, dz)) +
                   static_cast<float>(std::abs(from.y - to.y));
        }

        bool isFree(const world::BlockStorage& blocks, int x, int y, int z) {
            return !blocks.isSolid(x, y, z);
        }

        // куди потрапить моб, ступивши з at на сусідній стовпець
        std::optional<core::BlockPos> step(const world::BlockStorage& blocks, core::BlockPos at, int dx, int dz) {
            core::BlockPos to{at.x + dx, at.y, at.z + dz};
            if (dx != 0 && dz != 0) {
                // навскоси лише по рівному і якщо кути не заважають
                const bool open = isFree(blocks, to.x, at.y, at.z) && isFree(blocks, to.x, at.y + 1, at.z) &&
                                  isFree(blocks, at.x, at.y, to.z) && isFree(blocks, at.x, at.y + 1, to.z);
                return open && canStand(blocks, to) ? std::optional{to} : std::nullopt;
            }
            if (canStand(blocks, to)) {
                return to;
            }
            if (!isFree(blocks, to.x, to.y, to.z)) {
                ++to.y;  // стрибок: над головою теж має бути вільно
                return isFree(blocks, at.x, at.y + 2, at.z) && canStand(blocks, to) ? std::optional{to} : std::nullopt;
            }
            if (!isFree(blocks, to.x, to.y + 1, to.z)) {
                return std::nullopt;
            }
            for (int drop = 1; drop <= MAX_DROP; ++drop) {
                --to.y;
                if (canStand(blocks, to)) {
                    return to;
                }
            }
            return std::nullopt;
        }
    }  // namespace

    bool canStand(const world::BlockStorage& blocks, core::BlockPos feet) {
        if (!blocks.chunk(feet.x >> 4, feet.z >> 4)) {
            return false;
        }
        const auto& types = blocks.types();
        const auto* floor = types.find(blocks.getBlock(feet.x, feet.y - 1, feet.z));
        // паркан вищий за блок, на нього не вистрибнути
        return floor && floor->solid && !types.has<world::Fence>(*floor) && !types.has<world::Wall>(*floor) &&
               !types.has<world::FenceGate>(*floor) && isFree(blocks, feet.x, feet.y, feet.z) &&
               isFree(blocks, feet.x, feet.y + 1, feet.z);
    }

    // A*: щоразу беремо місце, через яке шлях обіцяє бути найкоротшим
    std::vector<core::BlockPos> findPath(const world::BlockStorage& blocks, core::BlockPos from, core::BlockPos to) {
        std::vector<Node> nodes{{.at = from, .parent = -1, .cost = 0.f}};
        std::unordered_map<std::uint32_t, int> known{{keyOf(from, from), 0}};  // блок -> місце в nodes
        using Entry = std::pair<float, int>;                                    // обіцяна довжина, місце в nodes
        std::priority_queue<Entry, std::vector<Entry>, std::greater<>> open;
        open.emplace(estimate(from, to), 0);

        int best = 0;
        float bestLeft = estimate(from, to);
        for (int visited = 0; visited < MAX_VISITED && !open.empty();) {
            const int current = open.top().second;
            open.pop();
            if (std::exchange(nodes[static_cast<std::size_t>(current)].done, true)) {
                continue;  // сюди вже дійшли коротшим шляхом
            }
            ++visited;
            const auto node = nodes[static_cast<std::size_t>(current)];  // копія: nodes росте
            if (const float left = estimate(node.at, to); left < bestLeft) {
                best = current;
                bestLeft = left;
            }
            if (node.at == to) {
                break;
            }
            for (int dx = -1; dx <= 1; ++dx) {
                for (int dz = -1; dz <= 1; ++dz) {
                    if (dx == 0 && dz == 0) {
                        continue;
                    }
                    const auto next = step(blocks, node.at, dx, dz);
                    if (!next) {
                        continue;
                    }
                    const float cost = node.cost + (dx != 0 && dz != 0 ? DIAGONAL : 1.f);
                    const auto [it, isNew] = known.try_emplace(keyOf(*next, from), static_cast<int>(nodes.size()));
                    if (isNew) {
                        nodes.push_back({.at = *next, .parent = current, .cost = cost});
                    } else if (auto& old = nodes[static_cast<std::size_t>(it->second)]; !old.done && cost < old.cost) {
                        old.cost = cost;
                        old.parent = current;
                    } else {
                        continue;
                    }
                    open.emplace(cost + estimate(*next, to), it->second);
                }
            }
        }

        std::vector<core::BlockPos> path;
        for (int i = best; i > 0; i = nodes[static_cast<std::size_t>(i)].parent) {
            path.push_back(nodes[static_cast<std::size_t>(i)].at);
        }
        std::ranges::reverse(path);
        return path;
    }
}  // namespace gc::game
