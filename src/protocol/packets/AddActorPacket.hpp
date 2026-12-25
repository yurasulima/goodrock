#pragma once

#include <string_view>

#include "Packet.hpp"

namespace gc::protocol {

    class AddActorPacket final : public OutboundPacket {
    public:
        AddActorPacket(std::uint64_t id, std::string_view type, Vec3 position)
            : entityId_{id}, type_{type}, position_{position} {}
        PacketId id() const override {
            return PacketId::ADD_ACTOR;
        }
        void write(BinaryWriter& writer) const override;

    private:
        std::uint64_t entityId_;
        std::string_view type_;
        Vec3 position_;
    };

}  // namespace gc::protocol
