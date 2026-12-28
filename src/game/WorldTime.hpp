#pragma once

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <optional>
#include <string_view>
#include <system_error>

// Час світу рахується в тіках від його створення: 20 тіків це секунда, 24000 це доба. 0 це схід сонця
namespace gc::game {
    inline constexpr std::int64_t DAY_LENGTH = 24'000;
    // клієнт отримує час 32-бітним числом, тому далі рахувати нема сенсу; це більше ніж півтора року гри
    inline constexpr std::int64_t MAX_TIME = 1'000'000'000;

    // що просять зробити з часом командою
    struct TimeChange {
        bool add;  // true: додати ticks до поточного часу, false: поставити саме стільки
        std::int64_t ticks;

        std::int64_t apply(std::int64_t now) const {
            return std::clamp(add ? now + ticks : ticks, std::int64_t{0}, MAX_TIME);
        }
    };

    // те, що після «/time »: set day, set 6000, add 1000; nullopt, якщо незрозуміло
    inline std::optional<TimeChange> parseTimeChange(std::string_view text) {
        const bool add = text.starts_with("add ");
        if (!add && !text.starts_with("set ")) {
            return std::nullopt;
        }
        text.remove_prefix(4);
        if (!add) {
            // години ті самі, що у ванілі
            if (text == "day") {
                return TimeChange{.add = false, .ticks = 1'000};
            }
            if (text == "noon") {
                return TimeChange{.add = false, .ticks = 6'000};
            }
            if (text == "night") {
                return TimeChange{.add = false, .ticks = 13'000};
            }
            if (text == "midnight") {
                return TimeChange{.add = false, .ticks = 18'000};
            }
        }
        std::int64_t ticks = 0;
        const auto* end = text.data() + text.size();
        const auto [stopped, error] = std::from_chars(text.data(), end, ticks);
        if (error != std::errc{} || stopped != end || ticks < 0 || ticks > MAX_TIME) {
            return std::nullopt;
        }
        return TimeChange{.add = add, .ticks = ticks};
    }
}  // namespace gc::game
