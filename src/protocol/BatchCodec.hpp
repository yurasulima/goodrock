#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "protocol/Types.hpp"

namespace gc::protocol {
    class PacketBatch {
    public:
        void add(std::uint32_t id, std::span<const std::uint8_t> body);
        std::vector<std::vector<std::byte>> take();
        bool empty() const {
            return packets_.data().empty();
        }

    private:
        BinaryWriter packets_;
    };

    // батч після NetworkSettings: з байтом способу стиснення
    std::vector<std::byte> encode(std::uint32_t id, std::span<const std::uint8_t> body);

    // батч до NetworkSettings: без нього
    std::vector<std::byte> encodeInitial(std::uint32_t id, std::span<const std::uint8_t> body);

    bool isNetworkSettingsRequest(std::span<const std::byte> batch);

    // nullopt, якщо батч зіпсований
    std::optional<std::vector<std::byte>> decompress(std::span<const std::byte> batch);
}  // namespace gc::protocol
