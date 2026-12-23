#include "Replication.hpp"

#include "entity/Components.hpp"
#include "protocol/packets/AddActorPacket.hpp"
#include "protocol/packets/MoveActorAbsolutePacket.hpp"

namespace gc::server {
    void replicate(const entt::registry& registry, Session& session, bool spawn) {
        // Wander є лише в мобів, тому гравці сюди не потрапляють
        const auto mobs = registry.view<const entity::Position, const entity::NetworkActor, const entity::Wander>();
        for (auto [e, position, actor, wander] : mobs.each()) {
            const protocol::Vec3 at{position.x, position.y, position.z};
            if (spawn) {
                session.sendPacket(protocol::AddActorPacket{actor.runtimeId, "minecraft:zombie", at});
            } else {
                session.sendPacket(protocol::MoveActorAbsolutePacket{actor.runtimeId, at});
            }
        }
    }
}