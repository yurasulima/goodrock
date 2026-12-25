#pragma once

#include <string_view>

#include "Packet.hpp"

namespace gc::protocol {
    class TextPacket final : public OutboundPacket {
    public:
        static constexpr std::uint8_t CHAT = 1;         // тип повідомлення
        static constexpr std::uint8_t WITH_AUTHOR = 1;  // категорія: автор + текст

        TextPacket(std::string_view author, std::string_view message) : author_{author}, message_{message} {}
        PacketId id() const override {
            return PacketId::TEXT;
        }
        void write(BinaryWriter& writer) const override {
            writer.boolean(false);  // не перекладати
            writer.u8(WITH_AUTHOR);
            writer.u8(CHAT);
            writer.string(author_);
            writer.string(message_);
            writer.string("");      // xuid
            writer.string("");      // platform chat id
            writer.boolean(false);  // без відфільтрованої версії
        }

    private:
        std::string_view author_;
        std::string_view message_;
    };

    // повідомлення від самого сервера, без автора
    class SystemTextPacket final : public OutboundPacket {
    public:
        explicit SystemTextPacket(std::string_view message) : message_{message} {}
        PacketId id() const override {
            return PacketId::TEXT;
        }
        void write(BinaryWriter& writer) const override {
            writer.boolean(false);  // не перекладати
            writer.u8(0);           // категорія: лише текст
            writer.u8(0);           // тип: простий текст
            writer.string(message_);
            writer.string("");      // xuid
            writer.string("");      // platform chat id
            writer.boolean(false);  // без відфільтрованої версії
        }

    private:
        std::string_view message_;
    };
}  // namespace gc::protocol
