#pragma once

#include <cstdint>
#include <string_view>

#include "Packet.hpp"

namespace gc::protocol {
    class LevelSoundPacket final : public OutboundPacket {
    public:
        static constexpr std::string_view DOOR_OPEN = "door.open";
        static constexpr std::string_view DOOR_CLOSE = "door.close";
        static constexpr std::string_view TRAPDOOR_OPEN = "trapdoor.open";
        static constexpr std::string_view TRAPDOOR_CLOSE = "trapdoor.close";
        static constexpr std::string_view ITEM_USE_ON = "item.use.on";
        static constexpr std::string_view CHEST_OPEN = "chest.open";
        static constexpr std::string_view CHEST_CLOSE = "chest.closed";
        static constexpr std::string_view ENDER_CHEST_OPEN = "enderchest.open";
        static constexpr std::string_view ENDER_CHEST_CLOSE = "enderchest.closed";
        static constexpr std::string_view BUCKET_FILL = "bucket.fill.water";
        static constexpr std::string_view BUCKET_EMPTY = "bucket.empty.water";
        static constexpr std::string_view GATE_OPEN = "fence_gate.open";
        static constexpr std::string_view GATE_CLOSE = "fence_gate.close";
        static constexpr std::string_view IGNITE = "ignite";
        // block: хеш блока, що звучить; дерево й мідь скриплять по-різному
        LevelSoundPacket(std::string_view sound, Vec3 position, std::int32_t block)
            : sound_{sound}, position_{position}, block_{block} {}
        PacketId id() const override {
            return PacketId::LEVEL_SOUND;
        }

        void write(BinaryWriter& w) const override {
            w.string(sound_);
            w.vec3(position_);
            w.varint(block_);
            w.string("");                          // хто звучить: не істота
            w.boolean(false);                      // не дитинча
            w.boolean(false);                      // далі тихіше
            w.le(static_cast<std::uint64_t>(-1));  // номер істоти: немає
            w.boolean(false);                      // окремої точки відтворення немає
        }

    private:
        std::string_view sound_;
        Vec3 position_;
        std::int32_t block_;
    };
}  // namespace gc::protocol
