#pragma once
#include "protocol/BinaryStream.hpp"
#include "protocol/PacketId.hpp"


namespace gc::protocol {
    class Packet {
    public:
        virtual ~Packet() = default;

        virtual PacketId id() const = 0;

        virtual void write(BinaryWriter &writer) const = 0;
        // перевизначають лише вхідні пакети
        virtual void read(BinaryReader& /*reader*/) {
            throw std::logic_error("read() не реалізовано");
        }
    };
}
