#pragma once

#include <array>
#include <string>
#include <string_view>

#include "Packet.hpp"
namespace gc::protocol {
    // колір гравця на локатор-барі, 0xAARRGGBB; у сусідніх гравців різний
    inline std::uint32_t playerColor(std::uint64_t id) {
        static constexpr std::array COLORS{0xffff5555u, 0xff55ff55u, 0xff55aaffu, 0xffffff55u,
                                           0xffff55ffu, 0xff55ffffu, 0xffffaa00u, 0xffffffffu};
        return COLORS[id % COLORS.size()];
    }

    class PlayerListAddPacket final : public OutboundPacket {
    public:
        PlayerListAddPacket(std::uint64_t id, const Uuid& uuid, std::string_view name)
            : entityId_{id}, uuid_{uuid}, name_{name} {}
        PacketId id() const override {
            return PacketId::PLAYER_LIST;
        }

        void write(BinaryWriter& w) const override {
            w.varuint(1);  // один запис
            w.varuint(1);  // варіант: додати
            w.u8(0);       // стара дія: додати
            w.uuid(uuid_);
            w.varint(static_cast<std::int64_t>(entityId_));
            w.string(name_);
            w.string("");  // xuid
            w.string("");  // playfab id
            w.string("");  // platform chat id
            w.i32(-1);     // платформа: Unknown (0 не є значенням enum)
            writeSkin(w);
            w.boolean(false);  // teacher
            w.boolean(false);  // host
            w.boolean(false);  // sub client
            w.le(playerColor(entityId_));
        }

    private:
        // тимчасовий білий скін 64x64 для всіх
        static void writeSkin(BinaryWriter& w) {
            static const std::string pixels(64 * 64 * 4, '\xff');
            w.string("goodcore.default");  // skin id
            w.string(R"({"geometry":{"default":"geometry.humanoid.custom"}})");
            w.le(std::uint32_t{64});  // ширина
            w.le(std::uint32_t{64});  // висота
            w.string(pixels);
            w.varuint(0);                  // анімації
            w.le(std::uint32_t{0});        // ширина плаща
            w.le(std::uint32_t{0});        // висота плаща
            w.string("");                  // пікселі плаща
            w.string("{}");                // геометрія
            w.string("");                  // версія geometry engine
            w.string("");                  // дані анімації
            w.string("");                  // cape id
            w.string("goodcore.default");  // full id
            w.u8(1);                       // руки: широкі
            w.i32(0);                      // колір шкіри
            w.varuint(0);                  // persona pieces
            w.varuint(0);                  // кольори частин
            w.boolean(false);              // premium
            w.boolean(false);              // persona
            w.boolean(false);              // плащ на класичному скіні
            w.boolean(true);               // primary user
            w.boolean(true);               // override appearance
            w.string("True");              // trusted
            w.string("");                  // profile hash
        }

        std::uint64_t entityId_;
        Uuid uuid_;
        std::string_view name_;
    };

    class PlayerListRemovePacket final : public OutboundPacket {
    public:
        explicit PlayerListRemovePacket(const Uuid& uuid) : uuid_{uuid} {}
        PacketId id() const override {
            return PacketId::PLAYER_LIST;
        }

        void write(BinaryWriter& w) const override {
            w.varuint(1);  // один запис
            w.varuint(0);  // варіант: прибрати
            w.u8(1);       // стара дія: прибрати
            w.uuid(uuid_);
        }

    private:
        Uuid uuid_;
    };
}  // namespace gc::protocol
