#pragma once

#include <cstdint>
#include <vector>

namespace gc::world {

    // Дані одного чанка (y 0..15): камінь, 3 шари землі, трава. Генерується один раз.
    const std::vector<std::uint8_t>& flatChunkPayload();

}  // namespace gc::world
