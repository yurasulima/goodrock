#pragma once

#include <cstdint>
#include <string_view>

namespace gc::world {
    std::int32_t blockHash(std::string_view name);
    std::int32_t airBlock();
}