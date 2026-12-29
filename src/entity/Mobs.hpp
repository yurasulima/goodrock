#pragma once

#include <algorithm>
#include <array>
#include <string_view>

namespace gc::entity {
    // моби, яких уміє ядро; новий вид дописуємо сюди
    inline constexpr std::array<std::string_view, 1> MOBS{"minecraft:zombie"};

    // та сама назва, але з MOBS, тож живе завжди; порожня, якщо ядро такого моба не знає
    constexpr std::string_view findMob(std::string_view name) {
        const auto it = std::ranges::find(MOBS, name);
        return it == MOBS.end() ? std::string_view{} : *it;
    }
}  // namespace gc::entity
