#include "Water.hpp"

#include <algorithm>
#include <ranges>
#include <tracy/Tracy.hpp>
#include <tuple>
#include <utility>

#include "BlockBreak.hpp"
#include "World.hpp"
#include "world/block/Blocks.hpp"

namespace gc::game {
    namespace {
        using core::BlockPos;

        // Рівень води: 0 джерело, від 1 до 7 дедалі мілкіша течія, 8 водоспад
        constexpr int SOURCE = 0;
        constexpr int LAST = 7;
        constexpr int FALLING = 8;
        constexpr int DRY = 9;          // води немає
        constexpr int SLOPE_REACH = 5;  // на скільки блоків течія «бачить» яму

        constexpr std::array<BlockPos, 4> SIDES{{{-1, 0, 0}, {1, 0, 0}, {0, 0, -1}, {0, 0, 1}}};

        BlockPos operator+(const BlockPos& a, const BlockPos& b) {
            return {a.x + b.x, a.y + b.y, a.z + b.z};
        }
        BlockPos below(const BlockPos& at) {
            return {at.x, at.y - 1, at.z};
        }
        BlockPos above(const BlockPos& at) {
            return {at.x, at.y + 1, at.z};
        }

        enum class Kind : std::uint8_t {
            OPEN,   // повітря
            PLANT,  // вода змиє: трава, пшениця
            WATER,
            WALL,
        };
        struct Cell {
            Kind kind;
            int level = DRY;
            bool hardens = false;  // сухий бетон
            bool isSource() const {
                return level == SOURCE;
            }
            bool isFree() const {
                return kind == Kind::OPEN || kind == Kind::PLANT;
            }
        };

                // Читає клітинки. Сусідні майже завжди в тому самому чанку, тому останній чанк пам'ятаємо
        class Reader {
        public:
            explicit Reader(const world::BlockStorage& blocks) : blocks_{blocks} {}

            Cell at(const BlockPos& pos) {
                const int cx = pos.x >> 4;
                const int cz = pos.z >> 4;
                if (!asked_ || cx != cx_ || cz != cz_) {
                    chunk_ = blocks_.chunk(cx, cz);
                    asked_ = true;
                    cx_ = cx;
                    cz_ = cz;
                }
                if (!chunk_ || !world::Chunk::insideHeight(pos.y)) {
                    return {Kind::WALL};  // у незавантажений чанк вода не тече
                }
                const auto hash = chunk_->getBlock(pos.x & 15, pos.y, pos.z & 15);
                if (hash == world::airBlock()) {
                    return {Kind::OPEN};
                }
                if (hash != hash_) {  // поспіль здебільшого йде той самий камінь
                    hash_ = hash;
                    cell_ = describe(hash);
                }
                if (cell_.kind != Kind::WATER &&
                    chunk_->getLiquid(pos.x & 15, pos.y, pos.z & 15) != world::airBlock()) {
                    return {Kind::WALL, SOURCE};  // мокра скриня: сюди не затече, а звідси тече
                }
                return cell_;
            }

        private:
            Cell describe(std::int32_t hash) const {
                const auto& types = blocks_.types();
                const auto* block = types.find(hash);
                if (block && types.has<world::Liquid>(*block)) {
                    return {Kind::WATER, std::min(block->index, FALLING)};  // властивість одна, номер стану це рівень
                }
                if (block && types.has<world::Hardens>(*block)) {
                    return {.kind = Kind::WALL, .hardens = true};
                }
                return {block && isWashable(types, *block) ? Kind::PLANT : Kind::WALL};
            }

            const world::BlockStorage& blocks_;
            const world::Chunk* chunk_ = nullptr;
            int cx_ = 0;
            int cz_ = 0;
            bool asked_ = false;
            std::int32_t hash_ = world::airBlock();
            Cell cell_{Kind::OPEN};
        };

                // який рівень має бути в клітинці, що сама не є джерелом
        int fedLevel(Reader& read, const BlockPos& at, const Cell& under) {
            if (read.at(above(at)).level != DRY) {
                return FALLING;
            }
            int nearest = DRY;
            int sources = 0;
            for (const auto& side : SIDES) {
                const auto next = read.at(at + side);
                if (next.level != DRY) {
                    sources += next.isSource();
                    nearest = std::min(nearest, next.level == FALLING ? 0 : next.level);
                }
            }
            // два джерела поруч над дном або над іншим джерелом дають третє: нескінченна криниця
            if (sources >= 2 && (under.isSource() || under.kind == Kind::WALL)) {
                return SOURCE;
            }
            return nearest < LAST ? nearest + 1 : DRY;
        }

        // У які боки текти, біт на кожен з SIDES. Якщо недалеко є яма, то лише до найближчої,
        // інакше в усі. Хвиля розходиться від at, кожна клітинка пам'ятає, з якого боку до неї дійшли
        unsigned slopes(Reader& read, const BlockPos& at) {
            constexpr int WIDTH = SLOPE_REACH * 2 + 1;
            std::array<std::uint8_t, WIDTH * WIDTH> from{};
            const auto seen = [&](int dx, int dz) -> std::uint8_t& {
                return from[static_cast<std::size_t>((dx + SLOPE_REACH) * WIDTH + dz + SLOPE_REACH)];
            };
            struct Step {
                int dx, dz;
            };
            // на колі номер n щонайбільше 4n клітинок, тому пам'ять виділяти не треба
            std::array<Step, SLOPE_REACH * 4> wave{};
            std::array<Step, SLOPE_REACH * 4> next{};
            std::size_t waveSize = 1;  // починаємо з {0, 0}
            constexpr std::uint8_t CLOSED = 0x80;
            seen(0, 0) = CLOSED;
            for (int distance = 1; distance <= SLOPE_REACH; ++distance) {
                std::size_t nextSize = 0;
                for (const auto& [dx, dz] : wave | std::views::take(waveSize)) {
                    for (std::size_t side = 0; side < SIDES.size(); ++side) {
                        const Step to{dx + SIDES[side].x, dz + SIDES[side].z};
                        auto& mark = seen(to.dx, to.dz);
                        if (mark == 0) {
                            next[nextSize++] = to;
                        }
                        if ((mark & CLOSED) == 0) {
                            mark |= distance == 1 ? static_cast<std::uint8_t>(1u << side) : seen(dx, dz) & 0x0f;
                        }
                    }
                }
                unsigned holes = 0;
                waveSize = 0;
                for (const auto& step : next | std::views::take(nextSize)) {
                    const BlockPos pos{at.x + step.dx, at.y, at.z + step.dz};
                    const auto cell = read.at(pos);
                    auto& mark = seen(step.dx, step.dz);
                    const auto sides = mark;
                    mark |= CLOSED;  // далі ця клітинка нових боків не отримує
                    if (cell.kind == Kind::WALL || cell.isSource()) {
                        continue;
                    }
                    if (read.at(below(pos)).kind != Kind::WALL) {
                        holes |= sides;
                    }
                    wave[waveSize++] = step;
                }
                if (holes != 0) {
                    return holes;
                }
            }
            return 0x0f;
        }

                // джерело це стояча вода, а все, що тече, для клієнта окремий блок
        std::int32_t waterBlock(const world::BlockRegistry& types, int level) {
            if (level == SOURCE) {
                return world::blocks::WATER.hash;
            }
            const auto& flowing = *types.find(world::blocks::FLOWING_WATER.hash);
            return types.with(flowing, {{.key = "liquid_depth", .value = level}});
        }

        void flow(World& world, const BlockPos& at, Kind kind, int level) {
            auto& blocks = world.blocks();
            if (kind == Kind::PLANT) {
                washAway(world, at);
            }
            blocks.setBlock(at.x, at.y, at.z, waterBlock(blocks.types(), level));
        }
        // сухий бетон твердне від води збоку або згори, але не знизу
        void harden(World& world, Reader& read, const BlockPos& at) {
            const bool wet = read.at(above(at)).level != DRY ||
                             std::ranges::any_of(SIDES, [&](const BlockPos& side) { return read.at(at + side).level != DRY; });
            if (!wet) {
                return;
            }
            auto& blocks = world.blocks();
            const auto& types = blocks.types();
            const auto* powder = types.find(blocks.getBlock(at.x, at.y, at.z));
            const auto* solid = types.find(types.get<world::Hardens>(*powder)->into);
            blocks.setBlock(at.x, at.y, at.z, solid->hash);
        }
        // один крок однієї клітинки
        void step(World& world, Reader& read, const BlockPos& at) {
            const auto cell = read.at(at);
            if (cell.level == DRY) {
                return;  // поки чекали, вода зникла
            }
            const auto under = read.at(below(at));
            int level = cell.level;
            if (!cell.isSource()) {
                level = fedLevel(read, at, under);
                if (level == DRY) {
                    world.blocks().setBlock(at.x, at.y, at.z, world::airBlock());
                    return;
                }
                const auto& blocks = world.blocks();
                if (blocks.getBlock(at.x, at.y, at.z) != waterBlock(blocks.types(), level)) {
                    flow(world, at, cell.kind, level);
                }
            }

            if (under.isFree()) {
                flow(world, below(at), under.kind, FALLING);
            }
            // течія розходиться вбік лише по дну, а джерело завжди
            if (level != SOURCE && under.kind != Kind::WALL) {
                return;
            }
            const int spread = level == FALLING ? 1 : level + 1;
            if (spread > LAST) {
                return;
            }
            unsigned open = 0;
            for (std::size_t side = 0; side < SIDES.size(); ++side) {
                open |= static_cast<unsigned>(read.at(at + SIDES[side]).isFree()) << side;
            }
            if (open == 0) {
                return;  // текти нікуди, яму можна не шукати
            }
            open &= slopes(read, at);
            for (std::size_t side = 0; side < SIDES.size(); ++side) {
                if ((open >> side & 1) != 0) {
                    const auto to = at + SIDES[side];
                    flow(world, to, read.at(to).kind, spread);
                }
            }
        }
    }  // namespace

    void Water::tick(World& world) {
        ZoneScoped;
        Reader read{world.blocks()};

        const auto due = std::exchange(queue_[now_], {});
        const auto count = static_cast<std::ptrdiff_t>(std::min(due.size(), PER_TICK));
        for (const auto& at : due | std::views::take(count)) {
            step(world, read, at);
        }
        auto& last = queue_[now_];  // щойно спорожнів, тож спливе через DELAY тіків
        now_ = (now_ + 1) % queue_.size();
        // хто не вліз, іде першим на наступному тіку
        queue_[now_].insert(queue_[now_].begin(), due.begin() + count, due.end());

        // будимо воду біля всього, що змінилося: і від гравців, і від самої течії
        for (const auto& at : world.blocks().takeTouched()) {
            for (const auto& pos : {at, below(at), above(at), at + SIDES[0], at + SIDES[1], at + SIDES[2], at + SIDES[3]}) {
                const auto cell = read.at(pos);
                if (cell.level != DRY) {
                    last.push_back(pos);
                }
                if (cell.hardens) {
                    harden(world, read, pos);
                }
            }
        }
        // однакові клітинки зводимо в одну; заразом сусідні опиняються поруч, і Reader рідше шукає чанк
        std::ranges::sort(last, {}, [](const BlockPos& p) { return std::tuple{p.x >> 4, p.z >> 4, p.y, p.x, p.z}; });
        const auto repeats = std::ranges::unique(last);
        last.erase(repeats.begin(), repeats.end());
    }

    std::size_t Water::awake() const {
        std::size_t total = 0;
        for (const auto& bucket : queue_) {
            total += bucket.size();
        }
        return total;
    }
}  // namespace gc::game