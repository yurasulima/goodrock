#pragma once
#include "../../core/BinaryStream.hpp"
#include "protocol/PacketId.hpp"

namespace gc::protocol {
    // сервер -> клієнт
    class OutboundPacket {
    public:
        virtual ~OutboundPacket() = default;
        virtual PacketId id() const = 0;
        virtual void write(BinaryWriter& writer) const = 0;
    };

    // клієнт -> сервер
    class InboundPacket {
    public:
        virtual ~InboundPacket() = default;
        virtual PacketId id() const = 0;
        virtual void read(BinaryReader& reader) = 0;
    };
}  // namespace gc::protocol
