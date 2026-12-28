#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

namespace gc::world {
    struct MapColor {
        std::uint8_t red, green, blue;

        bool operator==(const MapColor&) const = default;
    };

    // Яким кольором блок намальований на мапі; nullopt: крізь нього видно нижчий, як крізь скло
    std::optional<MapColor> mapColor(std::string_view block);
}  // namespace gc::world
