#include "Light.hpp"

#include <algorithm>
#include <array>
#include <bitset>
#include <optional>
#include <vector>

namespace gc::world {
    namespace {
        constexpr int MAX_LIGHT = 15;
        constexpr int REACH = MAX_LIGHT - 1;    // далі за стільки кроків світло вже не дійде
        constexpr int SIDE = REACH * 2 + 1;
        constexpr core::BlockPos STEPS[]{{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};

        // Околиця однієї точки: чанки шукаємо в мапі один раз, а не на кожен блок
        class Area {
        public:
            Area(const BlockStorage& blocks, core::BlockPos center)
                : types_{blocks.types()}, chunkX_{(center.x >> 4) - 1}, chunkZ_{(center.z >> 4) - 1} {
                for (int i = 0; i < 9; ++i) {
                    chunks_[static_cast<std::size_t>(i)] = blocks.chunk(chunkX_ + i / 3, chunkZ_ + i % 3);
                }
            }

            const Chunk* chunk(int x, int z) const {
                return chunks_[static_cast<std::size_t>(((x >> 4) - chunkX_) * 3 + (z >> 4) - chunkZ_)];
            }

            // nullptr поза чанками й поза висотою світу: світло звідти не приходить
            const Block* block(core::BlockPos at) const {
                const auto* found = Chunk::insideHeight(at.y) ? chunk(at.x, at.z) : nullptr;
                return found ? types_.find(found->getBlock(at.x & 15, at.y, at.z & 15)) : nullptr;
            }

            // чи є поруч бодай одне джерело; дивимося лише в палітри
            bool hasGlow(int y) const {
                const int from = std::max(y - REACH - Chunk::MIN_Y, 0) / Chunk::SIZE;
                const int to = std::min(y + REACH - Chunk::MIN_Y, Chunk::HEIGHT - 1) / Chunk::SIZE;
                for (const auto* found : chunks_) {
                    for (int i = from; found && i <= to; ++i) {
                        if (std::ranges::any_of(found->subChunks()[static_cast<std::size_t>(i)].palette(), [this](std::int32_t hash) {
                                const auto* block = types_.find(hash);
                                return block && block->glow > 0;
                            })) {
                            return true;
                        }
                    }
                }
                return false;
            }

            const BlockRegistry& types() const {
                return types_;
            }

        private:
            const BlockRegistry& types_;
            int chunkX_, chunkZ_;
            std::array<const Chunk*, 9> chunks_{};
        };

        // Хвиля від точки назовні, крок за кроком. see(блок, де він, кроків до нього) повертає найкраще світло на зараз;
        // хвиля стає, щойно далі світлішого вже не знайти
        template <class See>
        int spread(const Area& area, core::BlockPos from, See see) {
            const auto* start = area.block(from);
            if (!start || (start->opaque && start->glow == 0)) {
                return 0;
            }
            int best = see(*start, from, 0);
            if (start->opaque) {
                return best;
            }
            std::bitset<static_cast<std::size_t>(SIDE * SIDE * SIDE)> visited;
            const auto visit = [&](core::BlockPos at) {  // true, якщо тут ще не були
                const int number = ((at.x - from.x + REACH) * SIDE + at.z - from.z + REACH) * SIDE + at.y - from.y + REACH;
                auto bit = visited[static_cast<std::size_t>(number)];
                return !bit && (bit = true);
            };
            visit(from);
            thread_local std::vector<core::BlockPos> wave, next;  // щоб не просити пам'ять на кожен виклик
            wave.assign(1, from);
            for (int steps = 1; steps <= REACH && best < MAX_LIGHT - steps && !wave.empty(); ++steps) {
                next.clear();
                for (const auto at : wave) {
                    for (const auto step : STEPS) {
                        const core::BlockPos side{at.x + step.x, at.y + step.y, at.z + step.z};
                        if (!visit(side)) {
                            continue;
                        }
                        const auto* block = area.block(side);
                        if (!block) {
                            continue;
                        }
                        best = std::max(best, see(*block, side, steps));
                        if (!block->opaque) {
                            next.push_back(side);
                        }
                    }
                }
                wave.swap(next);
            }
            return best;
        }

        // y найвищого блока, що затуляє небо: непрозорого, листя чи води; нижче за світ, якщо стовпець порожній
        int skyFloor(const Area& area, int x, int z) {
            const auto* chunk = area.chunk(x, z);
            const auto& types = area.types();
            const auto clear = [&](std::int32_t hash) {
                const auto* block = types.find(hash);
                return block && !block->opaque && !types.has<Leaves>(*block) && !types.has<Liquid>(*block);
            };
            for (int i = Chunk::SUB_CHUNKS - 1; i >= 0; --i) {
                const auto& cube = chunk->subChunks()[static_cast<std::size_t>(i)];
                if (std::ranges::all_of(cube.palette(), clear)) {
                    continue;
                }
                for (int y = Chunk::SIZE - 1; y >= 0; --y) {
                    if (!clear(cube.get(x & 15, y, z & 15))) {
                        return Chunk::MIN_Y + i * Chunk::SIZE + y;
                    }
                }
            }
            return Chunk::MIN_Y - 1;
        }
    }  // namespace

    int blockLight(const BlockStorage& blocks, core::BlockPos at) {
        const Area area{blocks, at};
        if (!area.hasGlow(at.y)) {
            return 0;
        }
        return spread(area, at, [best = 0](const Block& block, core::BlockPos, int steps) mutable {
            return best = std::max(best, block.glow - steps);
        });
    }

    int skyLight(const BlockStorage& blocks, core::BlockPos at) {
        const Area area{blocks, at};
        std::array<std::optional<int>, static_cast<std::size_t>(SIDE * SIDE)> floors;  // кожен стовпець міряємо раз
        return spread(area, at, [&](const Block& block, core::BlockPos side, int steps) {
            auto& floor = floors[static_cast<std::size_t>((side.x - at.x + REACH) * SIDE + side.z - at.z + REACH)];
            if (!floor) {
                floor = skyFloor(area, side.x, side.z);
            }
            return !block.opaque && side.y > *floor ? MAX_LIGHT - steps : 0;
        });
    }
}  // namespace gc::world
