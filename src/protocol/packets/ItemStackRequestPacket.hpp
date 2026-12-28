#pragma once

#include <cstdint>
#include <vector>

#include "Packet.hpp"

namespace gc::protocol {
    struct StackSlot {
        std::uint8_t container = 0;
        std::uint8_t slot = 0;
        std::int32_t stackId = 0;  // який стак тут бачить клієнт; від'ємний: ще не знає
    };

    struct StackAction {
        enum class Type { MOVE, SWAP, REMOVE, DROP, CREATE, CRAFT, CONSUME };
        Type type;
        int count = 0;  // для CRAFT: скільки разів
        StackSlot from;
        StackSlot to;
        std::uint64_t creativeId = 0;  // лише для CREATE
        std::uint64_t recipeId = 0;    // лише для CRAFT
    };

    struct StackRequest {
        std::int32_t id = 0;
        bool supported = true;  // false: є дія, якої ми не знаємо
        std::vector<StackAction> actions;
    };

    // клієнт просить щось змінити в інвентарі
    class ItemStackRequestPacket final : public InboundPacket {
    public:
        PacketId id() const override {
            return PacketId::ITEM_STACK_REQUEST;
        }

        void read(BinaryReader& r) override {
            for (auto count = r.varuint(); count > 0; --count) {
                if (!readRequest(r, requests_.emplace_back())) {
                    return;  // довжина невідома, далі читати не можна
                }
            }
        }

        // один запит; false, якщо в ньому є дія, якої ми не знаємо
        static bool readRequest(BinaryReader& r, StackRequest& request) {
            request.id = static_cast<std::int32_t>(r.varint());
            for (auto actions = r.varuint(); actions > 0; --actions) {
                if (!readAction(r, request)) {
                    request.supported = false;
                    return false;
                }
            }
            for (auto strings = r.varuint(); strings > 0; --strings) {
                r.string();
            }
            r.i32();  // для чого рядки
            return true;
        }

        const std::vector<StackRequest>& requests() const {
            return requests_;
        }

    private:
        static StackSlot readSlot(BinaryReader& r) {
            StackSlot slot;
            slot.container = r.u8();
            if (r.boolean()) {
                r.le<std::uint32_t>();  // номер динамічного контейнера
            }
            slot.slot = r.u8();
            slot.stackId = r.i32();
            return slot;
        }

        static bool readAction(BinaryReader& r, StackRequest& request) {
            using Type = StackAction::Type;
            const auto kind = r.varuint();
            r.u8();  // той самий номер у старому форматі
            switch (kind) {
                case 0:    // взяти
                case 1: {  // покласти
                    StackAction action{.type = Type::MOVE};
                    action.count = r.u8();
                    action.from = readSlot(r);
                    action.to = readSlot(r);
                    request.actions.push_back(action);
                    return true;
                }
                case 2: {  // поміняти місцями
                    StackAction action{.type = Type::SWAP};
                    action.from = readSlot(r);
                    action.to = readSlot(r);
                    request.actions.push_back(action);
                    return true;
                }
                case 3:    // викинути
                case 4: {  // знищити: повернути в меню
                    StackAction action{.type = kind == 3 ? Type::DROP : Type::REMOVE};
                    action.count = r.u8();
                    action.from = readSlot(r);
                    if (kind == 3) {
                        r.boolean();  // випадково
                    }
                    request.actions.push_back(action);
                    return true;
                }
                case 5: {  // витратити на крафт
                    StackAction action{.type = Type::CONSUME};
                    action.count = r.u8();
                    action.from = readSlot(r);
                    request.actions.push_back(action);
                    return true;
                }
                case 9:          // копав цим предметом; міцність сервер рахує сам
                    r.varint();  // слот
                    r.varint();  // міцність
                    r.i32();     // номер стака
                    return true;
                case 10:    // скрафтити з того, що в сітці
                case 11: {  // скрафтити з книги рецептів
                    StackAction action{.type = Type::CRAFT};
                    action.recipeId = r.varuint();
                    action.count = r.u8();
                    if (kind == 11) {
                        for (auto count = r.varuint(); count > 0; --count) {
                            skipIngredient(r);
                        }
                    }
                    request.actions.push_back(action);
                    return true;
                }
                case 12: {  // взяти з креативного меню
                    StackAction action{.type = Type::CREATE};
                    action.creativeId = r.varuint();
                    r.u8();  // скільки разів
                    request.actions.push_back(action);
                    return true;
                }
                case 18:  // що мало вийти, на думку клієнта: рахуємо самі
                    for (auto count = r.varuint(); count > 0; --count) {
                        skipResult(r);
                    }
                    r.u8();
                    return true;
                default:
                    return false;
            }
        }

        static void skipIngredient(BinaryReader& r) {
            const auto kind = r.varuint();
            r.u8();  // той самий номер у старому форматі
            if (kind != 0) {
                r.string();  // ім'я, вираз або тег
            }
            if (kind == 1) {
                r.varint();  // metadata
            } else if (kind == 2) {
                r.le<std::uint16_t>();  // версія виразу
            }
            r.le<std::uint16_t>();  // кількість
        }

        static void skipResult(BinaryReader& r) {
            const bool present = r.varuint() != 0;
            r.u8();
            if (present) {
                r.string();  // ім'я предмета
                r.varint();  // metadata
            }
            r.le<std::uint16_t>();  // кількість
            r.varuint();            // блок
            r.string();             // дані предмета
        }

        std::vector<StackRequest> requests_;
    };
}  // namespace gc::protocol
