#pragma once

#include <cstddef>
#include <functional>
#include <mutex>
#include <span>
#include <vector>

namespace gc::server {

    class Session {
    public:
        void push(std::vector<std::byte> batch);  // мережевий потік
        void tick();                              // ігровий потік
        using Sender = std::function<void(const std::vector<std::byte>&)>;
        void setSender(Sender sender);
        void send(const std::vector<std::byte>& data);

        void sendPacket(std::uint32_t id, std::span<const std::uint8_t> body);
    private:
        Sender sender_;
        std::mutex mutex_;
        std::vector<std::vector<std::byte>> incoming_;
    };

}  // namespace gc::server