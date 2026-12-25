#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <initializer_list>
#include <string_view>

#include "Blocks.hpp"

namespace gc::world {
    // Властивість блока й усі її значення: «pillar_axis буває x, y або z».
    // Блок із кількома властивостями має по стану на кожне їх поєднання
    struct BlockProperty {
        enum class Kind : std::uint8_t { FLAG, NUMBER, WORD };

        std::string_view key;
        Kind kind;
        int count;                                 // скільки різних значень
        std::array<std::string_view, 12> words{};  // тільки для WORD

        constexpr BlockState state(int index) const {
            switch (kind) {
                case Kind::FLAG:
                    return {.key = key, .value = index != 0};
                case Kind::NUMBER:
                    return {.key = key, .value = static_cast<std::int32_t>(index)};
                default:
                    return {.key = key, .value = words.at(static_cast<std::size_t>(index))};
            }
        }
    };

    // так або ні
    constexpr BlockProperty flag(std::string_view key) {
        return {.key = key, .kind = BlockProperty::Kind::FLAG, .count = 2};
    }

    // число від 0 до max включно
    constexpr BlockProperty number(std::string_view key, int max) {
        return {.key = key, .kind = BlockProperty::Kind::NUMBER, .count = max + 1};
    }

    // одне зі слів
    constexpr BlockProperty words(std::string_view key, std::initializer_list<std::string_view> values) {
        BlockProperty property{.key = key, .kind = BlockProperty::Kind::WORD, .count = static_cast<int>(values.size())};
        std::ranges::copy(values, property.words.begin());
        return property;
    }
}  // namespace gc::world
