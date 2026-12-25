#pragma once

#include <cstdint>
#include <span>
#include <string_view>
#include <type_traits>
#include <variant>

#include "Types.hpp"
#include "core/BinaryStream.hpp"

namespace gc::protocol {
    // правило гри: значення буває так/ні, цілим або дробовим
    struct GameRule {
        std::string_view name;
        std::variant<bool, std::uint32_t, float> value;
    };

    inline void writeGameRules(BinaryWriter& w, std::span<const GameRule> rules) {
        w.varuint(rules.size());
        for (const auto& rule : rules) {
            w.string(rule.name);
            w.boolean(false);                   // гравець не може змінити в меню
            w.varuint(rule.value.index() + 1);  // тип: 1 bool, 2 ціле, 3 float
            std::visit(
                    [&w](auto value) {
                        using T = decltype(value);
                        if constexpr (std::is_same_v<T, bool>) {
                            w.boolean(value);
                        } else if constexpr (std::is_same_v<T, float>) {
                            w.f32(value);
                        } else {
                            w.le(value);
                        }
                    },
                    rule.value);
        }
    }
}  // namespace gc::protocol
