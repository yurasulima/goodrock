#pragma once

#include "protocol/BinaryStream.hpp"

#include <cstdint>
#include <vector>

namespace gc::protocol {

struct Packet {
    std::uint32_t id{};
    std::vector<std::uint8_t> body;
};

// Protocol 2225. Sent once resource packs are done.
std::vector<Packet> start_game_packets();

// Reply to RequestChunkRadius: flat stone world and PlayerSpawn.
std::vector<Packet> spawn_packets();

}  // namespace gc::protocol
