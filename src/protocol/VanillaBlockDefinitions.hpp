#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace gc::protocol {
    inline constexpr std::size_t BLOCK_DEFINITION_COUNT = 125;

    // Блоки, про які клієнт сам не знає, поки сервер їх не опише. Розкладку описано в .cpp
    std::span<const std::uint8_t> vanillaBlockDefinitions();
}  // namespace gc::protocol
