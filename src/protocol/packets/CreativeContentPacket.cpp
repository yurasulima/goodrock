#include "CreativeContentPacket.hpp"

#include <algorithm>
#include <array>

#include "protocol/ItemStack.hpp"

namespace gc::protocol {
    namespace {
        constexpr std::array<std::uint8_t, 3> CATEGORIES{1, 2, 4};  // спорядження (3) поки немає
    }

    void CreativeContentPacket::write(BinaryWriter& w) const {
        w.varuint(CATEGORIES.size());  // по одній групі без назви на вкладку
        for (const auto category : CATEGORIES) {
            w.u8(category);
            w.string("");
            writeItem(w, 0, 0, 0);  // без іконки
        }
        w.varuint(items_.size());
        std::uint32_t number = 1;
        for (const auto& item : items_) {
            w.varuint(number++);
            writeItem(w, item.id, 1, item.block);
            const auto group = std::ranges::find(CATEGORIES, item.category);
            w.varuint(static_cast<std::uint64_t>(group - CATEGORIES.begin()));
        }
    }
}  // namespace gc::protocol
