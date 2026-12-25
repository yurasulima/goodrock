#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

namespace gc::game {
    // числа такі самі, як у протоколі
    enum class GameMode : std::uint8_t { SURVIVAL = 0, CREATIVE = 1 };

    // режим так, як його пишуть у команді
    inline std::optional<GameMode> parseGameMode(std::string_view text) {
        if (text == "survival" || text == "s" || text == "0") {
            return GameMode::SURVIVAL;
        }
        if (text == "creative" || text == "c" || text == "1") {
            return GameMode::CREATIVE;
        }
        return std::nullopt;
    }
}  // namespace gc::game
