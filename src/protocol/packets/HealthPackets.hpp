#pragma once

#include <string_view>

#include "Packet.hpp"
#include "protocol/Constants.hpp"

namespace gc::protocol {
    // скільки сердець і ніжок показати; нуль сердець відкриває екран смерті
    class UpdateHealthPacket final : public OutboundPacket {
    public:
        UpdateHealthPacket(int health, int food) : health_{health}, food_{food} {}
        PacketId id() const override {
            return PacketId::UPDATE_ATTRIBUTES;
        }

        void write(BinaryWriter& w) const override {
            w.varuint(1);  // runtime id: сам гравець
            w.varuint(2);  // два атрибути
            writeAttribute(w, "minecraft:health", health_);
            writeAttribute(w, "minecraft:player.hunger", food_);
            w.varuint(0);  // tick
        }

    private:
        static constexpr float MAX = 20.f;  // і сердець, і ніжок

        static void writeAttribute(BinaryWriter& w, std::string_view name, int value) {
            w.f32(0.f);  // min
            w.f32(MAX);
            w.f32(static_cast<float>(value));
            w.f32(0.f);  // default min
            w.f32(MAX);  // default max
            w.f32(MAX);  // default
            w.string(name);
            w.varuint(0);  // модифікатори
        }

        int health_;
        int food_;
    };

    // анімація сутності: блимнути червоним або впасти
    class ActorEventPacket final : public OutboundPacket {
    public:
        enum class Event : std::uint8_t { HURT = 2, DEATH = 3, ATTACK = 4 };

        ActorEventPacket(std::uint64_t actor, Event event) : actor_{actor}, event_{event} {}
        PacketId id() const override {
            return PacketId::ACTOR_EVENT;
        }

        void write(BinaryWriter& w) const override {
            w.varuint(actor_);
            w.u8(static_cast<std::uint8_t>(event_));
            w.varint(0);       // дані: цим подіям не потрібні
            w.boolean(false);  // без окремої позиції
        }

    private:
        std::uint64_t actor_;
        Event event_;
    };

    // напис на екрані смерті; cause це ключ, клієнт сам його перекладає
    class DeathInfoPacket final : public OutboundPacket {
    public:
        // killer: хто вбив, теж ключем; порожньо, якщо ніхто
        DeathInfoPacket(std::string_view cause, std::string_view player, std::string_view killer = {})
            : cause_{cause}, player_{player}, killer_{killer} {}
        PacketId id() const override {
            return PacketId::DEATH_INFO;
        }

        void write(BinaryWriter& w) const override {
            w.string(cause_);
            w.varuint(killer_.empty() ? 1 : 2);  // параметри: хто загинув і від кого
            w.string(player_);
            if (!killer_.empty()) {
                w.string(killer_);
            }
        }

    private:
        std::string_view cause_;
        std::string_view player_;
        std::string_view killer_;
    };

    // клієнт шле його, коли натиснули «Відродитися», а ми відповідаємо, де з'явитися
    class RespawnPacket final : public OutboundPacket {
    public:
        static constexpr std::uint8_t SERVER_READY = 1;
        static constexpr std::uint8_t CLIENT_READY = 2;

        explicit RespawnPacket(Vec3 feet) : feet_{feet} {}
        PacketId id() const override {
            return PacketId::RESPAWN;
        }

        void write(BinaryWriter& w) const override {
            w.vec3({.x = feet_.x, .y = feet_.y + EYE_HEIGHT, .z = feet_.z});  // клієнт чекає позицію очей
            w.u8(SERVER_READY);
            w.varuint(1);  // runtime id: сам гравець
        }

    private:
        Vec3 feet_;
    };
}  // namespace gc::protocol