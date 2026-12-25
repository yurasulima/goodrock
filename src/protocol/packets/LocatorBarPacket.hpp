#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

#include "Packet.hpp"

namespace gc::protocol {
    // позначка на смужці над хотбаром
    struct Waypoint {
        enum class Action : std::uint8_t { ADD = 1, REMOVE = 2, UPDATE = 3 };

        Action action;
        Uuid id;  // за ним клієнт упізнає позначку
        Vec3 position;
        std::size_t icon;     // 0..3: що далі гравець, то менша
        std::uint32_t color;  // 0xAARRGGBB
    };

    class LocatorBarPacket final : public OutboundPacket {
    public:
        explicit LocatorBarPacket(std::vector<Waypoint> waypoints) : waypoints_{std::move(waypoints)} {}
        PacketId id() const override {
            return PacketId::LOCATOR_BAR;
        }

        void write(BinaryWriter& w) const override {
            w.varuint(waypoints_.size());
            for (const auto& waypoint : waypoints_) {
                w.uuid(waypoint.id);
                writeBody(w, waypoint);
                w.u8(std::to_underlying(waypoint.action));
            }
        }

    private:
        // які з полів клієнт має прочитати
        static std::uint32_t changedFields(Waypoint::Action action) {
            constexpr std::uint32_t POSITION = 1, TEXTURE = 4, SIZE = 8, ALL = 63;
            switch (action) {
                case Waypoint::Action::ADD:
                    return ALL;  // без будь-якого біта клієнт мовчки пропустить позначку
                case Waypoint::Action::UPDATE:
                    return POSITION | TEXTURE | SIZE;
                case Waypoint::Action::REMOVE:
                    break;
            }
            return 0;
        }

        static void writeBody(BinaryWriter& w, const Waypoint& waypoint) {
            static constexpr std::array<std::string_view, 4> TEXTURES{
                    "textures/ui/locator_bar_dot_0", "textures/ui/locator_bar_dot_1", "textures/ui/locator_bar_dot_2",
                    "textures/ui/locator_bar_dot_3"};
            static constexpr std::array SIZES{1.f, 1.f, 0.6f, 0.2f};

            w.le(changedFields(waypoint.action));
            // далі необов'язкові поля: перед кожним true, якщо воно є
            w.boolean(true);
            w.boolean(true);  // видима
            w.boolean(true);
            w.vec3(waypoint.position);
            w.varint(0);  // вимір: звичайний світ
            w.boolean(true);
            w.string(TEXTURES.at(waypoint.icon));
            w.boolean(true);
            w.f32(SIZES.at(waypoint.icon));  // ширина
            w.f32(SIZES.at(waypoint.icon));  // висота
            w.boolean(true);
            w.le(waypoint.color);
            w.boolean(true);
            w.boolean(false);  // позицію оновлює сервер, а не клієнт
            w.boolean(false);  // без прив'язки до сутності: далеких гравців клієнт не має
        }

        std::vector<Waypoint> waypoints_;
    };
}  // namespace gc::protocol
