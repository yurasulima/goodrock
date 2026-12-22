#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace gc::protocol {

    std::optional<std::vector<std::byte>> decompress(std::span<const std::byte> batch);
    std::vector<std::byte> encode(std::uint32_t id, std::span<const std::uint8_t> body);
}  // namespace gc::protocol