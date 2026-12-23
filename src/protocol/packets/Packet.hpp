#pragma once
#include "protocol/BinaryStream.hpp"
#include "protocol/PacketId.hpp"


namespace gc::protocol {
    class Packet {
    public:
        virtual ~Packet() = default;

        virtual PacketId id() const = 0;

        virtual void write(BinaryWriter &writer) const = 0;
    };
}
