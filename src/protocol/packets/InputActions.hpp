#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "InventoryTransactionPacket.hpp"
#include "ItemStackRequestPacket.hpp"

namespace gc::protocol {
    struct BlockAction {
        static constexpr int START = 0;
        static constexpr int ABORT = 1;
        static constexpr int DESTROY = 26;   // клієнт вважає, що докопав
        static constexpr int CONTINUE = 27;  // копає далі або перейшов на сусідній блок

        int action;
        int x, y, z;
        int face;
    };

    // хвіст PlayerAuthInput: усе, що йде після повороту голови
    struct InputActions {
        bool sneaking = false;
        bool sprinting = false;
        bool jumped = false;  // саме зараз відірвався від землі
        std::vector<BlockAction> blocks;
        std::optional<StackRequest> request;

        void read(BinaryReader& r) {
            for (auto flags = r.varuint(); flags > 0; --flags) {
                constexpr std::int64_t SNEAKING = 8;
                constexpr std::int64_t SPRINTING = 20;
                constexpr std::int64_t START_JUMPING = 31;
                const auto flag = r.varint();
                sneaking |= flag == SNEAKING;
                sprinting |= flag == SPRINTING;
                jumped |= flag == START_JUMPING;
            }
            r.varuint();  // миша, дотик чи геймпад
            r.varuint();  // режим екрана
            r.varint();   // модель взаємодії
            r.f32();      // куди цілиться
            r.f32();
            r.varuint();  // тік клієнта
            r.vec3();     // зсув за тік

            if (r.boolean()) {
                InventoryTransactionPacket::skipItemUse(r);
            }
            if (r.boolean()) {
                request.emplace();
                if (!ItemStackRequestPacket::readRequest(r, *request)) {
                    return;  // довжина невідома, далі читати не можна
                }
            }
            if (r.boolean()) {
                for (auto count = r.varuint(); count > 0; --count) {
                    BlockAction action{};
                    action.action = static_cast<int>(r.varint());
                    action.x = static_cast<int>(r.varint());
                    action.y = static_cast<int>(r.varint());
                    action.z = static_cast<int>(r.varint());
                    action.face = static_cast<int>(r.varint());
                    blocks.push_back(action);
                }
            }
            // далі транспорт і камера: поки не потрібні
        }
    };
}  // namespace gc::protocol
