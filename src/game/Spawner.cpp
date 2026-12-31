#include "Spawner.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <optional>
#include <string_view>
#include "mobs/Mobs.hpp"
#include "Spawning.hpp"
#include "World.hpp"
namespace gc::game {
    namespace {
        using Place = entity::Spawns::Place;

        constexpr int RADIUS = 6;                  // у скількох чанках від гравця щось з'являється
        constexpr int SIDE = RADIUS * 2 + 1;
        constexpr unsigned CHUNK_CHANCE = 200;     // чанк пробує в середньому раз на стільки тіків
        constexpr float TOO_CLOSE = 24.f;          // ближче до гравця ніхто не з'являється

        constexpr int MAX_MOBS = 200;              // на весь світ
        // у квадраті 9x9 чанків, окремо надворі й у печерах
        constexpr int MAX_MONSTERS = 8;
        constexpr int MAX_ANIMALS = 4;
        constexpr float NEARBY = 4.5f * 16.f;      // половина цього квадрата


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


        struct Choice {
            std::string_view type;
            entity::Spawns spawns;
        };

        // хто саме з'явиться: у кого weight більший, той випадає частіше
        std::optional<Choice> choose(std::mt19937& random, Place place) {
            const auto kinds = mobs().samples().view<const entity::Mob, const entity::Spawns>();
            int total = 0;
            for (auto [kind, mob, spawns] : kinds.each()) {
                total += spawns.place == place ? spawns.weight : 0;
            }
            if (total == 0) {
                return std::nullopt;
            }
            int left = roll(random, 1, total);
            for (auto [kind, mob, spawns] : kinds.each()) {
                if (spawns.place != place) {
                    continue;
                }
                left -= spawns.weight;
                if (left <= 0) {
                    return Choice{.type = mob.type, .spawns = spawns};
                }
            }
            return std::nullopt;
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
        const auto spots = standingSpots(world.blocks(), x, z);
        if (!spots.empty()) {
            spawnPack(world, spots.front(), Place::GRASS, true);  // тварини лише надворі
        }
        bool surface = true;  // найвища підлога надворі, решта вже печери й підвали
        for (const auto& spot : spots) {
            spawnPack(world, spot, Place::DARK, surface);
            surface = false;
        }
    }

    void Spawner::spawnPack(World& world, core::BlockPos first, Place place, bool surface) {
        const auto center = feetAt(first);
        int total = 0;
        int nearby = 0;
        for (auto [e, position, natural, spawns] :
             world.registry().view<const entity::Position, const entity::Natural, const entity::Spawns>().each()) {
            ++total;
            nearby += spawns.place == place && natural.surface == surface && std::abs(position.x - center.x) <= NEARBY &&
                      std::abs(position.z - center.z) <= NEARBY;
        }
        // спершу ліміти: порахувати мобів дешевше, ніж світло
        const int limit = place == Place::GRASS ? MAX_ANIMALS : MAX_MONSTERS;
        if (total >= MAX_MOBS || nearby >= limit || !canAppear(world, first, place)) {
            return;
        }

        auto& random = world.random();
        const auto choice = choose(random, place);
        if (!choice) {
            return;
        }
        const int size = roll(random, choice->spawns.packMin, choice->spawns.packMax);
        for (int i = 0; i < size && total < MAX_MOBS; ++i) {
            // що більше їх поруч, то менший шанс на ще одного
            if (roll(random, 1, limit) <= nearby) {
                continue;
            }
            auto at = first;
            if (i > 0) {
                const int x = first.x + roll(random, -PACK_SPREAD, PACK_SPREAD);
                const int z = first.z + roll(random, -PACK_SPREAD, PACK_SPREAD);
                const auto spots = standingSpots(world.blocks(), x, z);
                // на схилі підлога в сусіда трохи вище чи нижче
                const auto level = std::ranges::find_if(spots, [&](core::BlockPos spot) { return std::abs(spot.y - first.y) <= 2; });
                if (level == spots.end() || !canAppear(world, *level, place)) {
                    continue;
                }
                at = *level;
            }
            world.commands().push(SpawnMob{
                    .position = feetAt(at), .type = choice->type, .natural = entity::Natural{.surface = surface}});
            ++nearby;
            ++total;
        }
    }

    bool Spawner::canAppear(const World& world, core::BlockPos at, Place place) const {
        if (nearestPlayer(feetAt(at)) < TOO_CLOSE * TOO_CLOSE) {
            return false;
        }
        const bool night = isNight(world.time());
        return place == Place::GRASS ? isLitGrass(world.blocks(), at, night) : isDark(world.blocks(), at, night);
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
