#pragma once

#include <cstdint>

namespace gc::protocol {

    enum class PacketId : std::uint32_t {
        LOGIN = 1,
        PLAY_STATUS = 2,
        RESOURCE_PACKS_INFO = 6,
        RESOURCE_PACK_STACK = 7,
        RESOURCE_PACK_CLIENT_RESPONSE = 8,
        REQUEST_CHUNK_RADIUS = 69,
        SET_LOCAL_PLAYER_AS_INITIALIZED = 113,
        PLAYER_AUTH_INPUT = 144,
    };

}  // namespace gc::protocol