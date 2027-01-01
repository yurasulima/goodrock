#pragma once

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

#include "item/ItemStack.hpp"
#include <array>
#include <span>
namespace gc::world {
    // предмети, що лежать у блоці: скриня
    struct Container {
        std::vector<ItemStack> slots;

        // де друга половина великої скрині: крок 1 або -1 по одній з осей; обидва 0, якщо скриня звичайна
        std::int8_t pairX = 0;
        std::int8_t pairZ = 0;

        bool isPaired() const {
            return pairX != 0 || pairZ != 0;
        }
    };
    struct EnderChest {
        std::array<ItemStack, 0> slots;
    };

    // половина ліжка: за цими даними клієнт його малює
    struct BedData {
        std::array<ItemStack, 0> slots;
        std::uint8_t color = 0;  // 0 білий, далі як у вовни
    };

    // піч: час рахуємо в тіках
    struct Furnace {
        static constexpr int INPUT = 0;  // номери слотів із протоколу
        static constexpr int FUEL = 1;
        static constexpr int OUTPUT = 2;

        std::array<ItemStack, 3> slots{};
        int burnLeft = 0;   // скільки ще горітиме паливо
        int burnTotal = 0;  // скільки воно горить усього
        int cooked = 0;     // скільки вже плавиться предмет
    };

    // рамка: предмет у ній і скільки разів його повернули
    struct ItemFrame {
        std::array<ItemStack, 1> slots{};
        int turns = 0;  // по 45 градусів, від 0 до 7
    };

    // табличка: рядки тексту розділені \n
    struct Sign {
        std::array<ItemStack, 0> slots;
        std::string text;
    };

    // Дані одного блока, яким замало хеша стану.
    // Нові види дописувати лише в кінець: місце в списку записується на диск

    using BlockEntity = std::variant<Container, Furnace, EnderChest, ItemFrame, Sign, BedData>;
    // усе, що лежить у блоці, хоч би що це було
    inline std::span<ItemStack> slotsOf(BlockEntity& entity) {
        return std::visit([](auto& data) { return std::span<ItemStack>{data.slots}; }, entity);
    }
    inline std::span<const ItemStack> slotsOf(const BlockEntity& entity) {
        return std::visit([](const auto& data) { return std::span<const ItemStack>{data.slots}; }, entity);
    }

    struct PlacedBlockEntity {
        std::uint32_t cell;  // місце в чанку, Chunk::cellAt
        BlockEntity entity;
    };
}  // namespace gc::world
