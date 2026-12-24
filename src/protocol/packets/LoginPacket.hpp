#pragma once

#include <string>

#include "Packet.hpp"

namespace gc::protocol {
    // хто заходить на сервер
    struct Identity {
        std::string name;  // порожнє, якщо прочитати не вдалося
        Uuid uuid{};       // завжди той самий для одного гравця
    };

    // перший пакет клієнта: токен з іменем та номером гравця
    class LoginPacket final : public InboundPacket {
    public:
        PacketId id() const override { return PacketId::LOGIN; }
        // std::exception, якщо дані зіпсовані
        void read(BinaryReader& r) override;

        const Identity& identity() const { return identity_; }

    private:
        Identity identity_;
    };
}  // namespace gc::protocol