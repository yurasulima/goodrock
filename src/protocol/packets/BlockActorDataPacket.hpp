#pragma once

#include <optional>
#include <string_view>

#include "Packet.hpp"

namespace gc::protocol {
    // друга половина великої скрині
    struct ChestPair {
        int x, z;
    };

    // Блок-сутність для клієнта, мережевий NBT. Вміст скрині сюди не входить: його шле вікно
    inline void writeBlockEntity(BinaryWriter& w, std::string_view name, int x, int y, int z,
                                 std::optional<ChestPair> pair = {}) {
        const auto integer = [&w](std::string_view key, int value) {
            w.u8(3);
            w.string(key);
            w.varint(value);
        };
        w.u8(10);  // compound без імені
        w.string("");
        w.u8(8);  // рядок
        w.string("id");
        w.string(name);
        integer("x", x);
        integer("y", y);
        integer("z", z);
        if (pair) {
            integer("pairx", pair->x);
            integer("pairz", pair->z);
        }
        w.u8(0);  // кінець compound
    }

    class BlockActorDataPacket final : public OutboundPacket {
    public:
        BlockActorDataPacket(std::string_view name, int x, int y, int z, std::optional<ChestPair> pair = {})
            : name_{name}, x_{x}, y_{y}, z_{z}, pair_{pair} {}
        PacketId id() const override {
            return PacketId::BLOCK_ACTOR_DATA;
        }
        void write(BinaryWriter& w) const override {
            w.blockPos(x_, y_, z_);
            writeBlockEntity(w, name_, x_, y_, z_, pair_);
        }

    private:
        std::string_view name_;
        int x_, y_, z_;
        std::optional<ChestPair> pair_;
    };
}  // namespace gc::protocol
