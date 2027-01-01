#include "Replication.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#include <utility>
#include "protocol/packets/MobPackets.hpp"
#include "entity/Components.hpp"
#include "protocol/packets/AddActorPacket.hpp"
#include "protocol/packets/AddItemActorPacket.hpp"
#include "protocol/packets/AddPlayerPacket.hpp"
#include "protocol/packets/ItemActorPackets.hpp"
#include "protocol/packets/LocatorBarPacket.hpp"
#include "protocol/packets/MoveActorAbsolutePacket.hpp"
#include "protocol/packets/PlayerListPacket.hpp"
#include "protocol/packets/RemoveActorPacket.hpp"
#include "world/item/Items.hpp"
#include "protocol/packets/SleepPackets.hpp"
namespace gc::server {
    namespace {
        // кут у градусах пакується в один байт
        std::uint8_t angleByte(float degrees) {
            return static_cast<std::uint8_t>(static_cast<int>(std::fmod(degrees, 360.f) * 256.f / 360.f) & 0xff);
        }

        // моб дивиться туди, куди йде
        std::uint8_t yawByte(const entity::Velocity& v) {
            float degrees = std::atan2(-v.x, v.z) * 180.f / std::numbers::pi_v<float>;
            if (degrees < 0.f) {
                degrees += 360.f;
            }
            return static_cast<std::uint8_t>(static_cast<int>(degrees * 256.f / 360.f) & 0xff);
        }

        protocol::AddItemActorPacket addItem(std::uint64_t id, const entity::DroppedItem& item,
                                             const protocol::Vec3& position, const entity::Velocity& v) {
            constexpr float TICK = 0.05f;
            const protocol::ItemStack stack{.id = item.id,
                                            .stackId = static_cast<std::int32_t>(id),
                                            .count = item.count,
                                            .block = world::items().blockOf(item.id)};
            return {id, stack, position, {v.x * TICK, v.y * TICK, v.z * TICK}};
        }

        float distance(const protocol::Vec3& a, const protocol::Vec3& b) {
            return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z);
        }

        // що далі гравець, то менша позначка
        std::size_t waypointIcon(float blocks) {
            return blocks < 179.f ? 0 : blocks < 230.f ? 1 : blocks < 281.f ? 2 : 3;
        }
    }  // namespace

    void replicate(const entt::registry& registry, const entity::SpatialGrid& grid, entity::Position center,
                   Session& session, std::unordered_map<std::uint64_t, std::uint64_t>& known, std::uint64_t tick) {
        // з'являється ближче 32, зникає далі 36: щоб моб на межі не блимав
        constexpr float ENTER = 32.f;
        constexpr float LEAVE = 36.f;

        grid.query(center.x, center.z, LEAVE, [&](entt::entity e) {
            const auto* item = registry.try_get<entity::DroppedItem>(e);
            if (item && item->count == 0) {
                return;  // щойно підібрали або злили з іншим
            }
            const auto& position = registry.get<entity::Position>(e);
            const auto id = registry.get<entity::NetworkActor>(e).runtimeId;
            const float dx = position.x - center.x;
            const float dz = position.z - center.z;
            const auto it = known.find(id);
            const bool isKnown = it != known.end();
            const float limit = isKnown ? LEAVE : ENTER;
            if (dx * dx + dz * dz > limit * limit) {
                return;
            }
            if (isKnown) {
                it->second = tick;
            } else {
                known.emplace(id, tick);
            }
            const protocol::Vec3 at{position.x, position.y, position.z};
            if (item) {
                if (!isKnown) {
                    session.sendPacket(addItem(id, *item, at, registry.get<entity::Velocity>(e)));
                } else if (item->moved) {
                    const protocol::Vec3 middle{at.x, at.y + 0.125f, at.z};  // клієнт чекає середину предмета
                    session.sendPacket(protocol::MoveActorAbsolutePacket{id, middle, 0});
                }
                if (isKnown && item->grown) {
                    session.sendPacket(protocol::ItemCountPacket{id, item->count});
                }
            } else if (!isKnown) {
                const auto& body = registry.get<entity::Body>(e);
                session.sendPacket(protocol::AddActorPacket{id, registry.get<entity::Mob>(e).type, at, body.width, body.height});
                if (registry.all_of<entity::Burning>(e)) {
                    session.sendPacket(protocol::ActorFirePacket{id, true});
                }
            } else {
                const auto yaw = angleByte(registry.get<entity::Mob>(e).yaw);
                session.sendPacket(protocol::MoveActorAbsolutePacket{id, at, yaw});
            }
        });
        // кого цього тіка не було поруч, того прибираємо
        std::erase_if(known, [&](const auto& entry) {
            if (entry.second == tick) {
                return false;
            }
            session.sendPacket(protocol::RemoveActorPacket{entry.first});
            return true;
        });
    }

    void replicatePlayers(const std::vector<PlayerView>& players, std::uint64_t self, Session& session,
                          std::unordered_set<std::uint64_t>& known) {
        // з'являється ближче 64, зникає далі 72: щоб не блимав на межі
        constexpr float ENTER = 64.f;
        constexpr float LEAVE = 72.f;

        const auto me = std::ranges::find(players, self, &PlayerView::id);
        if (me == players.end()) {
            return;
        }
        std::unordered_set<std::uint64_t> seen;
        for (const auto& p : players) {
            if (p.id == self || !p.visible) {
                continue;
            }
            const float dx = p.position.x - me->position.x;
            const float dz = p.position.z - me->position.z;
            const float limit = known.contains(p.id) ? LEAVE : ENTER;
            if (dx * dx + dz * dz > limit * limit) {
                continue;  // далеко: якщо клієнт його бачив, нижче приберемо
            }
            seen.insert(p.id);
            if (!known.contains(p.id)) {
                session.sendPacket(
                        protocol::AddPlayerPacket{p.id, uuidFor(p.id), p.name, p.position, static_cast<int>(p.mode)});
                if (p.bed) {
                    session.sendPacket(protocol::SleepPacket{p.id, p.bed});
                }
            } else {
                const protocol::Vec3 eyes{p.position.x, p.position.y + protocol::EYE_HEIGHT, p.position.z};
                session.sendPacket(protocol::MoveActorAbsolutePacket{p.id, eyes, angleByte(p.look.pitch),
                                                                     angleByte(p.look.yaw), angleByte(p.look.headYaw)});
            }

        }
        for (const auto id : known) {
            if (!seen.contains(id)) {
                session.sendPacket(protocol::RemoveActorPacket{id});
            }
        }
        known = std::move(seen);
    }

    std::unordered_set<std::uint64_t> visibleIds(const std::vector<PlayerView>& players) {
        std::unordered_set<std::uint64_t> ids;
        ids.reserve(players.size());
        for (const auto& p : players) {
            if (p.visible) {
                ids.insert(p.id);
            }
        }
        return ids;
    }

    void replicateWaypoints(const std::vector<PlayerView>& players, const std::unordered_set<std::uint64_t>& visible,
                            std::uint64_t self, Session& session,
                            std::unordered_map<std::uint64_t, SentWaypoint>& sent) {
        using Action = protocol::Waypoint::Action;

        const auto me = std::ranges::find(players, self, &PlayerView::id);
        if (me == players.end()) {
            return;
        }
        std::vector<protocol::Waypoint> changes;
        const auto add = [&changes](Action action, std::uint64_t id, const SentWaypoint& waypoint) {
            changes.push_back({.action = action,
                               .id = uuidFor(id),
                               .position = waypoint.position,
                               .icon = waypoint.icon,
                               .color = protocol::playerColor(id)});
        };

        // хто вийшов або загинув, того прибираємо
        std::erase_if(sent, [&](const auto& entry) {
            if (visible.contains(entry.first)) {
                return false;
            }
            add(Action::REMOVE, entry.first, entry.second);
            return true;
        });

        for (const auto& p : players) {
            if (p.id == self || !p.visible) {
                continue;
            }
            const float away = distance(p.position, me->position);
            const SentWaypoint now{.position = p.position, .icon = waypointIcon(away)};
            const auto [it, isNew] = sent.try_emplace(p.id, now);
            if (isNew) {
                add(Action::ADD, p.id, now);
                continue;
            }
            // здалеку крок убік майже не зсуває позначку: шлемо, коли напрямок змінився десь на градус
            if (distance(p.position, it->second.position) > away * 0.02f || now.icon != it->second.icon) {
                it->second = now;
                add(Action::UPDATE, p.id, now);
            }
        }
        if (!changes.empty()) {
            session.sendPacket(protocol::LocatorBarPacket{std::move(changes)});
        }
    }
}  // namespace gc::server
