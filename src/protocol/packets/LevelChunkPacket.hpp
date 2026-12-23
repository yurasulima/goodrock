#pragma once

#include "Packet.hpp"

namespace gc::protocol {

    class LevelChunkPacket final : public OutboundPacket {
    public:
        LevelChunkPacket(std::int32_t chunkX, std::int32_t chunkZ, std::span<const std::uint8_t> payload)
            : chunkX_{chunkX}, chunkZ_{chunkZ}, payload_{payload} {}
        PacketId id() const override {
            return PacketId::LEVEL_CHUNK;
        }
        void write(BinaryWriter& writer) const override;

    private:
        std::int32_t chunkX_;
        std::int32_t chunkZ_;
        std::span<const std::uint8_t> payload_;  // живе довше за пакет
    };

}  // namespace gc::protocol
