#include "Spawner.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>

#include "Spawning.hpp"
#include "World.hpp"

namespace gc::game {
    namespace {
        constexpr int RADIUS = 6;                  // у скількох чанках від гравця щось з'являється
        constexpr int SIDE = RADIUS * 2 + 1;
        constexpr unsigned CHUNK_CHANCE = 200;     // чанк пробує в середньому раз на стільки тіків
        constexpr float TOO_CLOSE = 24.f;          // ближче до гравця ніхто не з'являється

        constexpr int MAX_MOBS = 200;              // на весь світ
        constexpr int MAX_NEARBY = 8;              // у квадраті 9x9 чанків, окремо надворі й у печерах
        constexpr float NEARBY = 4.5f * 16.f;      // половина цього квадрата

        constexpr int PACK_MIN = 2;
        constexpr int PACK_MAX = 4;
        constexpr int PACK_SPREAD = 4;             // як далеко від першого стають решта

        constexpr float DESPAWN_FROM = 32.f;       // ближче не зникають ніколи
        constexpr float DESPAWN_ALWAYS = 128.f;    // а далі зникають одразу
        constexpr unsigned DESPAWN_CHANCE = 800;   // між ними в середньому за стільки тіків

        int roll(std::mt19937& random, int from, int to) {
            return from + static_cast<int>(random() % static_cast<unsigned>(to - from + 1));
        }

        entity::Position feetAt(core::BlockPos at) {
            return {.x = static_cast<float>(at.x) + 0.5f, .y = static_cast<float>(at.y), .z = static_cast<float>(at.z) + 0.5f};
        }

        int chunkOf(float v) {
            return static_cast<int>(std::floor(v)) >> 4;
        }

        bool isInside(int dx, int dz) {
            return dx * dx + dz * dz <= RADIUS * RADIUS;
        }
    }  // namespace

    void Spawner::tick(World& world) {
        players_.clear();
        for (auto [e, position] : world.registry().view<const entity::Player, const entity::Position>().each()) {
            players_.push_back(position);
        }
        despawn(world);

        auto& random = world.random();
        for (const auto& player : players_) {
            // Одне число на весь квадрат 13x13: кожному чанку дістається рівно 1 шанс із 200,
            // а кидати кубик 169 разів не треба
            const int number = static_cast<int>(random() % CHUNK_CHANCE);
            const int dx = number % SIDE - RADIUS;
            const int dz = number / SIDE - RADIUS;
            if (!isInside(dx, dz)) {
                continue;
            }
            const int cx = chunkOf(player.x) + dx;
            const int cz = chunkOf(player.z) + dz;
            // чанк, спільний для кількох гравців, не має пробувати частіше за інші
            const auto sharing = std::ranges::count_if(players_, [&](const entity::Position& other) {
                return isInside(cx - chunkOf(other.x), cz - chunkOf(other.z));
            });
            if (roll(random, 1, static_cast<int>(sharing)) == 1) {
                trySpawn(world, cx, cz);
            }
        }
    }

    void Spawner::despawn(World& world) {
        for (auto [e, position, natural] : world.registry().view<const entity::Position, const entity::Natural>().each()) {
            const float distance = nearestPlayer(position);
            if (distance > DESPAWN_ALWAYS * DESPAWN_ALWAYS ||
                (distance > DESPAWN_FROM * DESPAWN_FROM && world.random()() % DESPAWN_CHANCE == 0)) {
                world.commands().push(Despawn{e});
            }
        }
    }

    void Spawner::trySpawn(World& world, int cx, int cz) {
        const int x = cx * 16 + roll(world.random(), 0, 15);
        const int z = cz * 16 + roll(world.random(), 0, 15);
        bool surface = true;  // найвища підлога надворі, решта вже печери й підвали
        for (const auto& spot : standingSpots(world.blocks(), x, z)) {
            spawnPack(world, spot, surface);
            surface = false;
        }
    }

    void Spawner::spawnPack(World& world, core::BlockPos first, bool surface) {
        const auto center = feetAt(first);
        int total = 0;
        int nearby = 0;
        for (auto [e, position, natural] : world.registry().view<const entity::Position, const entity::Natural>().each()) {
            ++total;
            nearby += natural.surface == surface && std::abs(position.x - center.x) <= NEARBY &&
                      std::abs(position.z - center.z) <= NEARBY;
        }
        // спершу ліміти: порахувати мобів дешевше, ніж світло
        if (total >= MAX_MOBS || nearby >= MAX_NEARBY || !canAppear(world, first)) {
            return;
        }

        auto& random = world.random();
        const int size = roll(random, PACK_MIN, PACK_MAX);
        for (int i = 0; i < size && total < MAX_MOBS; ++i) {
            // що більше їх поруч, то менший шанс на ще одного
            if (roll(random, 1, MAX_NEARBY) <= nearby) {
                continue;
            }
            auto at = first;
            if (i > 0) {
                const int x = first.x + roll(random, -PACK_SPREAD, PACK_SPREAD);
                const int z = first.z + roll(random, -PACK_SPREAD, PACK_SPREAD);
                const auto spots = standingSpots(world.blocks(), x, z);
                // на схилі підлога в сусіда трохи вище чи нижче
                const auto level = std::ranges::find_if(spots, [&](core::BlockPos spot) { return std::abs(spot.y - first.y) <= 2; });
                if (level == spots.end() || !canAppear(world, *level)) {
                    continue;
                }
                at = *level;
            }
            world.commands().push(SpawnMob{.position = feetAt(at), .natural = entity::Natural{.surface = surface}});
            ++nearby;
            ++total;
        }
    }

    bool Spawner::canAppear(const World& world, core::BlockPos at) const {
        return nearestPlayer(feetAt(at)) >= TOO_CLOSE * TOO_CLOSE && isDark(world.blocks(), at, isNight(world.time()));
    }

    float Spawner::nearestPlayer(entity::Position to) const {
        float nearest = std::numeric_limits<float>::max();
        for (const auto& player : players_) {
            const float dx = player.x - to.x;
            const float dy = player.y - to.y;
            const float dz = player.z - to.z;
            nearest = std::min(nearest, dx * dx + dy * dy + dz * dz);
        }
        return nearest;
    }
}  // namespace gc::game
