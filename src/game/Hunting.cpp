#include "Hunting.hpp"

#include <cmath>
#include <optional>

#include "PathFinder.hpp"
#include "World.hpp"
#include "entity/Bounds.hpp"
#include "entity/Wander.hpp"

namespace gc::game {
    namespace {
        // числа з ванільного файла zombie.json
        constexpr float NOTICE = 25.f;        // звідки помічає
        constexpr float LOSE = 35.f;          // далі забуває
        constexpr int FORGET_TICKS = 17 * 20; // стільки пам'ятає того, кого не бачить
        constexpr int DAMAGE = 3;             // на звичайній складності

        constexpr float SPEED = 2.3f;         // блоків за секунду
        constexpr float JUMP = 9.6f;          // з кроком тіка виходить 1.2 блока
        constexpr float REACH = 1.4f;         // два тіла по 0.3 і ще 0.8 руки
        constexpr float CLOSE = 0.9f;         // ближче не підходить
        constexpr int ATTACK_TICKS = 20;      // удар раз на секунду
        constexpr int LOOK_TICKS = 10;        // очі працюють не щотіка: промінь коштує дорожче за все інше
        constexpr int PATH_TICKS = 20;
        constexpr float CROWD = 0.7f;         // ближче одне до одного розштовхуються
        constexpr float EYES = 1.62f;

        core::BlockPos cellOf(const entity::Position& p) {
            return {.x = static_cast<int>(std::floor(p.x)),
                    .y = static_cast<int>(std::floor(p.y + 0.01f)),
                    .z = static_cast<int>(std::floor(p.z))};
        }

        float distance(const entity::Position& a, const entity::Position& b) {
            return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z);
        }

        // чи немає між очима непрозорого блока; через скло видно
        bool sees(const world::BlockStorage& blocks, const entity::Position& from, const entity::Position& to) {
            constexpr float STEP = 0.25f;
            const int steps = static_cast<int>(distance(from, to) / STEP);
            for (int i = 1; i < steps; ++i) {
                const float part = static_cast<float>(i) / static_cast<float>(steps);
                const auto at = cellOf({.x = from.x + (to.x - from.x) * part,
                                        .y = from.y + (to.y - from.y) * part + EYES,
                                        .z = from.z + (to.z - from.z) * part});
                const auto* block = blocks.types().find(blocks.getBlock(at.x, at.y, at.z));
                if (block && block->opaque) {
                    return false;
                }
            }
            return true;
        }

        // Щоб сотня зомбі не думала в той самий тік: у кожного своя черга
        bool isTurn(const World& world, entt::entity e, int period) {
            return (world.ticks() + static_cast<int>(entt::to_entity(e))) % period == 0;
        }

        void findPrey(const World& world, entt::registry& registry) {
            const auto prey = registry.view<const entity::Prey, const entity::Position>();
            if (prey.begin() == prey.end()) {
                return;
            }
            for (auto [e, position, wander] :
                 registry.view<const entity::Position, const entity::Wander>(entt::exclude<entity::Hunting>).each()) {
                if (!isTurn(world, e, LOOK_TICKS)) {
                    continue;
                }
                std::optional<entt::entity> target;
                float nearest = NOTICE;
                for (const auto player : prey) {
                    const auto& at = prey.get<const entity::Position>(player);
                    const float away = distance(position, at);
                    if (away < nearest && sees(world.blocks(), position, at)) {
                        nearest = away;
                        target = player;
                    }
                }
                if (target) {
                    hunt(registry, e, *target);
                }
            }
        }

        // ціль ще у грі, не надто далеко, і бачили її не так давно
        bool isStillHunting(const World& world, const entt::registry& registry, entt::entity e, entity::Hunting& hunting) {
            if (!registry.valid(hunting.target) || !registry.all_of<entity::Prey>(hunting.target)) {
                return false;
            }
            const auto& from = registry.get<entity::Position>(e);
            const auto& to = registry.get<entity::Position>(hunting.target);
            if (distance(from, to) > LOSE) {
                return false;
            }
            ++hunting.unseen;
            if (isTurn(world, e, LOOK_TICKS) && sees(world.blocks(), from, to)) {
                hunting.unseen = 0;
            }
            return hunting.unseen < FORGET_TICKS;
        }

        // Ціль може стрибати: ведемо до підлоги під нею
        core::BlockPos floorUnder(const world::BlockStorage& blocks, core::BlockPos at) {
            for (int drop = 0; drop < 4; ++drop) {
                if (canStand(blocks, {.x = at.x, .y = at.y - drop, .z = at.z})) {
                    at.y -= drop;
                    break;
                }
            }
            return at;
        }

        // куди йти просто зараз; nullopt: стояти
        std::optional<entity::Position> nextPoint(const World& world, entt::entity e, entity::Hunting& hunting,
                                                  const entity::Position& from, const entity::Position& to, bool onGround) {
            const auto here = cellOf(from);
            if (onGround && (!hunting.searched || isTurn(world, e, PATH_TICKS))) {
                hunting.path = findPath(world.blocks(), here, floorUnder(world.blocks(), cellOf(to)));
                hunting.next = 0;
                hunting.searched = true;
            }
            while (hunting.next < hunting.path.size() && hunting.path[hunting.next] == here) {
                ++hunting.next;
            }
            if (hunting.next < hunting.path.size()) {
                const auto& at = hunting.path[hunting.next];
                return entity::Position{.x = static_cast<float>(at.x) + 0.5f, .y = static_cast<float>(at.y), .z = static_cast<float>(at.z) + 0.5f};
            }
            // шлях пройдено: останній крок просто до цілі, якщо вона справді поруч
            const bool isNear = std::hypot(to.x - from.x, to.z - from.z) < 2.f && std::abs(to.y - from.y) < 1.f;
            return isNear ? std::optional{to} : std::nullopt;
        }

        // розштовхує зомбі, що збилися в одну точку
        void keepApart(const World& world, const entt::registry& registry, entt::entity e, const entity::Position& from,
                       entity::Velocity& velocity) {
            world.grid().query(from.x, from.z, CROWD, [&](entt::entity other) {
                if (other == e || !registry.valid(other) || !registry.all_of<entity::Mob>(other)) {
                    return;
                }
                const auto& at = registry.get<entity::Position>(other);
                const float dx = from.x - at.x;
                const float dz = from.z - at.z;
                const float away = std::hypot(dx, dz);
                if (away >= CROWD || std::abs(from.y - at.y) > 1.5f) {
                    return;
                }
                if (away < 0.01f) {  // стоять точно в одній точці: розходяться за номером
                    velocity.x += e < other ? 1.f : -1.f;
                    return;
                }
                velocity.x += dx / away;
                velocity.z += dz / away;
            });
        }
    }  // namespace

    void hunt(entt::registry& registry, entt::entity mob, entt::entity target) {
        // хто стоїть на місці (без Wander), той не полює; творчий режим і мертвих не чіпають
        if (registry.valid(target) && registry.all_of<entity::Prey>(target) && registry.all_of<entity::Wander>(mob)) {
            registry.emplace_or_replace<entity::Hunting>(mob, entity::Hunting{.target = target});
        }
    }

    void tickHunting(World& world, entt::registry& registry) {
        findPrey(world, registry);
        const auto& blocks = world.blocks();
        for (auto [e, hunting, position, velocity, mob] :
             registry.view<entity::Hunting, const entity::Position, entity::Velocity, entity::Mob>().each()) {
            if (!isStillHunting(world, registry, e, hunting)) {
                velocity.x = 0.f;
                velocity.z = 0.f;
                registry.remove<entity::Hunting>(e);  // далі знову блукає
                continue;
            }
            hunting.cooldown = hunting.cooldown > 0 ? hunting.cooldown - 1 : 0;
            if (registry.all_of<entity::Knocked>(e)) {
                continue;  // летить від удару
            }
            const auto target = registry.get<entity::Position>(hunting.target);
            const auto feet = cellOf(position);
            const bool onGround = velocity.y <= 0.f && blocks.isSolid(feet.x, static_cast<int>(std::floor(position.y - 0.05f)), feet.z);

            const float dx = target.x - position.x;
            const float dz = target.z - position.z;
            const bool sameLevel = std::abs(target.y - position.y) < entity::HEIGHT;
            if (hunting.cooldown == 0 && sameLevel && std::abs(dx) < REACH && std::abs(dz) < REACH && sees(blocks, position, target)) {
                hunting.cooldown = ATTACK_TICKS;
                world.mobEvents().push_back({.id = registry.get<entity::NetworkActor>(e).runtimeId, .kind = MobEvent::Kind::ATTACKED});
                world.playerHits().push_back({.target = hunting.target, .damage = DAMAGE, .from = position});
            }

            velocity.x = 0.f;
            velocity.z = 0.f;
            if (sameLevel && std::hypot(dx, dz) < CLOSE) {
                mob.yaw = entity::yawTowards(dx, dz);  // уже впритул: лише дивиться
            } else if (const auto point = nextPoint(world, e, hunting, position, target, onGround)) {
                const float px = point->x - position.x;
                const float pz = point->z - position.z;
                if (const float away = std::hypot(px, pz); away > 0.01f) {
                    velocity.x = px / away * SPEED;
                    velocity.z = pz / away * SPEED;
                    mob.yaw = entity::yawTowards(px, pz);
                }
                if (onGround && point->y > position.y + 0.5f) {
                    velocity.y = JUMP;
                }
            } else {
                mob.yaw = entity::yawTowards(dx, dz);
            }
            if (onGround) {
                keepApart(world, registry, e, position, velocity);
            }
        }
    }
}  // namespace gc::game
