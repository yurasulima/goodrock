#pragma once

#include <cstdint>
#include <string_view>

#include "Packet.hpp"

namespace gc::protocol {
    // Звук із ресурсів гри за назвою. На відміну від LevelSoundPacket, тут можна змінити висоту
    class PlaySoundPacket final : public OutboundPacket {
    public:
        static constexpr std::string_view BURP = "random.burp";

        // pitch: 1 звичайна висота, 0.5 удвічі нижче
        PlaySoundPacket(std::string_view sound, Vec3 position, float volume, float pitch)
            : sound_{sound}, position_{position}, volume_{volume}, pitch_{pitch} {}
        PacketId id() const override {
            return PacketId::PLAY_SOUND;
        }

        void write(BinaryWriter& w) const override {
            const auto eighths = [](float v) { return static_cast<std::int32_t>(v * 8.f); };
            w.string(sound_);
            w.blockPos(eighths(position_.x), eighths(position_.y), eighths(position_.z));  // у восьмих блока
            w.f32(volume_);
            w.f32(pitch_);
            w.varint(0);       // не повторювати
            w.boolean(false);  // далеким не чути
            w.boolean(false);  // номера звуку немає
            w.boolean(false);  // грати з початку
            w.boolean(false);  // і без затримки
            w.boolean(false);  // ні до кого не прив'язаний
        }

    private:
        std::string_view sound_;
        Vec3 position_;
        float volume_, pitch_;
    };
}  // namespace gc::protocol
