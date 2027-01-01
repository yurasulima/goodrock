#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "Packet.hpp"

namespace gc::protocol {
    // друга половина великої скрині
    struct ChestPair {
        int x, z;
    };

    // предмет, який видно в рамці
    struct FramedItem {
        std::string_view name;
        std::uint16_t damage = 0;
        std::int64_t map = 0;  // 0: не мапа
        float degrees = 0.f;   // на скільки повернутий
    };

    // Блок-сутність для клієнта, мережевий NBT. Вміст скрині сюди не входить: його шле вікно
    inline void writeBlockEntity(BinaryWriter& w, std::string_view name, int x, int y, int z,
                                 std::optional<ChestPair> pair = {}, std::optional<FramedItem> framed = {},
                                 const std::optional<std::string>& text = {}) {
        const auto integer = [&w](std::string_view key, int value) {
            w.u8(3);
            w.string(key);
            w.varint(value);
        };
        const auto real = [&w](std::string_view key, float value) {
            w.u8(5);
            w.string(key);
            w.f32(value);
        };
        const auto compound = [&w](std::string_view key) {
            w.u8(10);
            w.string(key);
        };
        w.u8(10);  // compound без імені
        w.string("");
        w.u8(8);  // рядок
        w.string("id");
        w.string(name);
        integer("x", x);
        integer("y", y);
        integer("z", z);

        if (name == "Bed") {
            w.u8(1);  // байт
            w.string("color");
            w.u8(0);  // поки лише біле
        }

        if (pair) {
            integer("pairx", pair->x);
            integer("pairz", pair->z);
        }
        if (framed) {
            compound("Item");
            w.u8(8);  // рядок
            w.string("Name");
            w.string(framed->name);
            w.u8(1);  // байт
            w.string("Count");
            w.u8(1);
            w.u8(2);  // два байти
            w.string("Damage");
            w.le(std::uint16_t{0});
            if (framed->damage != 0 || framed->map != 0) {
                compound("tag");
                if (framed->damage != 0) {
                    integer("Damage", framed->damage);
                }
                if (framed->map != 0) {
                    w.u8(4);  // вісім байтів
                    w.string("map_uuid");
                    w.varint(framed->map);
                }
                w.u8(0);  // кінець tag
            }
            w.u8(0);  // кінець Item
            real("ItemRotation", framed->degrees);
            real("ItemDropChance", 1.f);
        }
        if (text) {
            const auto side = [&](std::string_view key, std::string_view words) {
                compound(key);
                w.u8(8);  // рядок
                w.string("Text");
                w.string(words);
                integer("SignTextColor", static_cast<std::int32_t>(0xff000000));  // чорний
                w.u8(0);
            };
            side("FrontText", *text);
            side("BackText", "");
            w.u8(1);  // байт
            w.string("IsWaxed");
            w.u8(1);  // навощена: клієнт не пропонує її редагувати
        }
        w.u8(0);  // кінець compound
    }

    class BlockActorDataPacket final : public OutboundPacket {
    public:
        BlockActorDataPacket(std::string_view name, int x, int y, int z, std::optional<ChestPair> pair = {},
                             std::optional<FramedItem> framed = {}, std::optional<std::string> text = {})
            : name_{name}, x_{x}, y_{y}, z_{z}, pair_{pair}, framed_{framed}, text_{std::move(text)} {}
        PacketId id() const override {
            return PacketId::BLOCK_ACTOR_DATA;
        }
        void write(BinaryWriter& w) const override {
            w.blockPos(x_, y_, z_);
            writeBlockEntity(w, name_, x_, y_, z_, pair_, framed_, text_);
        }

    private:
        std::string_view name_;
        int x_, y_, z_;
        std::optional<ChestPair> pair_;
        std::optional<FramedItem> framed_;
        std::optional<std::string> text_;
    };
}  // namespace gc::protocol
