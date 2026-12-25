#include "CreativeContentPacket.hpp"

namespace gc::protocol {
    namespace {
        constexpr std::uint8_t CATEGORIES = 2;

        void writeItem(BinaryWriter& w, const CreativeItem& item) {
            const bool empty = item.id == 0;
            w.varint(item.id);
            w.le(static_cast<std::uint16_t>(empty ? 0 : 1));
            w.varuint(0);  // metadata
            w.varint(item.block);
            if (empty) {
                w.varuint(0);
                return;
            }
            w.varuint(10);           // далі 10 байтів даних предмета
            w.le(std::uint16_t{0});  // без NBT
            w.le(std::uint32_t{0});  // CanPlaceOn
            w.le(std::uint32_t{0});  // CanDestroy
        }
    }  // namespace

    void CreativeContentPacket::write(BinaryWriter& w) const {
        w.varuint(CATEGORIES);  // по одній групі без назви на вкладку
        for (std::uint8_t category = 1; category <= CATEGORIES; ++category) {
            w.u8(category);
            w.string("");
            writeItem(w, {});  // без іконки
        }
        w.varuint(items_.size());
        std::uint32_t number = 1;
        for (const auto& item : items_) {
            w.varuint(number++);
            writeItem(w, item);
            w.varuint(item.category - 1u);  // номер групи
        }
    }
}  // namespace gc::protocol
