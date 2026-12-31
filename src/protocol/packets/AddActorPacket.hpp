#pragma once

#include <string_view>

#include "Packet.hpp"

namespace gc::protocol {

    class AddActorPacket final : public OutboundPacket {
    public:
        // width і height це розмір тіла в блоках
        AddActorPacket(std::uint64_t id, std::string_view type, Vec3 position, float width, float height)
            : entityId_{id}, type_{type}, position_{position}, width_{width}, height_{height} {}
        PacketId id() const override {
            return PacketId::ADD_ACTOR;
        }
        void write(BinaryWriter& writer) const override;

    private:
        std::uint64_t entityId_;
        std::string_view type_;
        Vec3 position_;
        float width_;
        float height_;
    };

}  // namespace gc::protocol
