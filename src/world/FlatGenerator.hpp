#pragma once

#include <cstdint>
#include <vector>

namespace gc::world {

    // Дані одного чанка: камінь на висоті 0..15
    std::vector<std::uint8_t> flatChunkPayload();

}  // namespace gc::world
