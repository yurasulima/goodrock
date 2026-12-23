#pragma once

#include <cstddef>
#include <functional>
#include <mutex>
#include <span>
#include <vector>

#include "protocol/BinaryStream.hpp"
#include "protocol/PacketId.hpp"
#include "protocol/packets/Packet.hpp"

namespace gc::server {

    class Session {
    public:
        void push(std::vector<std::byte> batch);  // мережевий потік
        void tick();                              // ігровий потік
        using Sender = std::function<void(const std::vector<std::byte>&)>;
        void setSender(Sender sender);
        void send(const std::vector<std::byte>& data);
        void handleBatch(std::span<const std::byte> batch);
        void sendPacket(const  protocol::Packet& packet);
        void sendPacket(protocol::PacketId id, std::span<const std::uint8_t> body);
    private:
        void handleLogin();
        void handleResourcePackResponse(gc::protocol::BinaryReader& packet);
        void handleChunkRadiusRequest();
        void sendAll(const std::vector<gc::protocol::Packet>& packets);
        Sender sender_;
        std::mutex mutex_;
        std::vector<std::vector<std::byte>> incoming_;
    };

}  // namespace gc::server