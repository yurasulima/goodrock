#include "Replication.hpp"

#include <cmath>
#include <numbers>
#include "protocol/packets/AddItemActorPacket.hpp"
#include "world/item/Items.hpp"
#include "entity/Components.hpp"
#include "entity/SpatialGrid.hpp"
#include "protocol/packets/AddActorPacket.hpp"
#include "protocol/packets/AddPlayerPacket.hpp"
#include "protocol/packets/MoveActorAbsolutePacket.hpp"
#include "protocol/packets/RemoveActorPacket.hpp"

namespace gc::server {
    namespace {
        // 0..360 градусів пакуються в один байт
        std::uint8_t yawByte(const entity::Velocity &v) {
            float degrees = std::atan2(-v.x, v.z) * 180.f / std::numbers::pi_v<float>;
            if (degrees < 0.f) {
                degrees += 360.f;
            }
            return static_cast<std::uint8_t>(static_cast<int>(degrees * 256.f / 360.f) & 0xff);
        }

        protocol::AddItemActorPacket addItem(std::uint64_t id, const entity::DroppedItem &item,
                                             const protocol::Vec3 &position, const entity::Velocity &v) {
            constexpr float TICK = 0.05f;
            const auto *known = world::findItem(item.id);
            const protocol::ItemStack stack{
                .id = item.id,
                .stackId = static_cast<std::int32_t>(id),
                .count = item.count,
                .block = known ? known->block.hash : 0
            };
            return {id, stack, position, {v.x * TICK, v.y * TICK, v.z * TICK}};
        }
    }

    std::uint8_t angleByte(float degrees) {
        return static_cast<std::uint8_t>(static_cast<int>(std::fmod(degrees, 360.f) * 256.f / 360.f) & 0xff);
    }

    void replicatePlayers(const std::vector<PlayerView> &players, std::uint64_t self,
                          Session &session, std::unordered_set<std::uint64_t> &known) {
        std::unordered_set<std::uint64_t> seen;
        for (const auto &p: players) {
            if (p.id == self) {
                continue;
            }
            // поки без обмеження дальності: гравців мало
            seen.insert(p.id);
            if (!known.contains(p.id)) {
                session.sendPacket(protocol::AddPlayerPacket{p.id, uuidFor(p.id), p.name, p.position});
            } else {
                const protocol::Vec3 eyes{p.position.x, p.position.y + 1.62f, p.position.z};
                session.sendPacket(protocol::MoveActorAbsolutePacket{
                    p.id, eyes, angleByte(p.look.pitch), angleByte(p.look.yaw), angleByte(p.look.headYaw)
                });
            }
        }
        for (const auto id: known) {
            if (!seen.contains(id)) {
                session.sendPacket(protocol::RemoveActorPacket{id});
            }
        }
        known = std::move(seen);
    }

    void replicate(const entt::registry &registry, const entity::SpatialGrid &grid, entity::Position center,
                   Session &session, std::unordered_set<std::uint64_t> &known) {
        // з'являється ближче 32, зникає далі 36: щоб моб на межі не блимав
        constexpr float ENTER = 32.f;
        constexpr float LEAVE = 36.f;

        std::unordered_set<std::uint64_t> seen;
        grid.query(center.x, center.z, LEAVE, [&](entt::entity e) {
            const auto &position = registry.get<entity::Position>(e);
            const auto id = registry.get<entity::NetworkActor>(e).runtimeId;
            const float dx = position.x - center.x;
            const float dz = position.z - center.z;
            const bool isKnown = known.contains(id);
            const float limit = isKnown ? LEAVE : ENTER;
            if (dx * dx + dz * dz > limit * limit) {
                return;
            }
            seen.insert(id);
            const protocol::Vec3 at{position.x, position.y, position.z};
            if (const auto *item = registry.try_get<entity::DroppedItem>(e)) {
                if (!isKnown) {
                    session.sendPacket(addItem(id, *item, at, registry.get<entity::Velocity>(e)));
                } else if (item->moved) {
                    const protocol::Vec3 middle{at.x, at.y + 0.125f, at.z}; // клієнт чекає середину предмета
                    session.sendPacket(protocol::MoveActorAbsolutePacket{id, middle, 0});
                }
            } else if (!isKnown) {
                session.sendPacket(protocol::AddActorPacket{id, "minecraft:zombie", at});
            } else {
                // тут як було
                const auto yaw = yawByte(registry.get<entity::Velocity>(e));
                session.sendPacket(protocol::MoveActorAbsolutePacket{id, at, yaw});
            }
        });
        for (const auto id: known) {
            if (!seen.contains(id)) {
                session.sendPacket(protocol::RemoveActorPacket{id});
            }
        }
        known = std::move(seen);
    }
}
