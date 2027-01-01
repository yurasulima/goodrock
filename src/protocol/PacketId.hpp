#pragma once

#include <cstdint>

namespace gc::protocol {
    enum class PacketId : std::uint32_t {
        LOGIN = 1,
        PLAY_STATUS = 2,

        DISCONNECT = 5,
        RESOURCE_PACKS_INFO = 6,
        RESOURCE_PACK_STACK = 7,
        RESOURCE_PACK_CLIENT_RESPONSE = 8,
        TEXT = 9,
        SET_TIME = 10,
        START_GAME = 11,
        ADD_PLAYER = 12,
        ADD_ACTOR = 13,
        REMOVE_ACTOR = 14,
        ADD_ITEM_ACTOR = 15,

        TAKE_ITEM_ACTOR = 17,
        MOVE_ACTOR_ABSOLUTE = 18,
        MOVE_PLAYER = 19,

        UPDATE_BLOCK = 21,

        LEVEL_EVENT = 25,
        BLOCK_EVENT = 26,
        ACTOR_EVENT = 27,

        UPDATE_ATTRIBUTES = 29,
        INVENTORY_TRANSACTION = 30,
        MOB_EQUIPMENT = 31,

        INTERACT = 33,

        PLAYER_ACTION = 36,

        SET_ACTOR_DATA = 39,
        SET_ACTOR_MOTION = 40,
        ANIMATE = 44,

        RESPAWN = 45,
        CONTAINER_OPEN = 46,
        CONTAINER_CLOSE = 47,

        INVENTORY_CONTENT = 49,
        INVENTORY_SLOT = 50,
        CONTAINER_SET_DATA = 51,

        CRAFTING_DATA = 52,

        BLOCK_ACTOR_DATA = 56,

        LEVEL_CHUNK = 58,

        SET_PLAYER_GAME_TYPE = 62,
        PLAYER_LIST = 63,

        CLIENTBOUND_MAP_ITEM_DATA = 67,
        MAP_INFO_REQUEST = 68,
        REQUEST_CHUNK_RADIUS = 69,
        CHUNK_RADIUS_UPDATED = 70,
        
        AVAILABLE_COMMANDS = 76,
        COMMAND_REQUEST = 77,

        PLAY_SOUND = 86,

        SET_LOCAL_PLAYER_AS_INITIALIZED = 113,

        NETWORK_CHUNK_PUBLISHER_UPDATE = 121,
        LEVEL_SOUND = 123,

        NETWORK_SETTINGS = 143,
        PLAYER_AUTH_INPUT = 144,
        CREATIVE_CONTENT = 145,

        ITEM_STACK_REQUEST = 147,
        ITEM_STACK_RESPONSE = 148,

        PACKET_VIOLATION_WARNING = 156,

        ITEM_REGISTRY = 162,

        UPDATE_ABILITIES = 187,

        DEATH_INFO = 189,

        REQUEST_NETWORK_SETTINGS = 193,

        JIGSAW_STRUCTURE_DATA = 313,

        VOXEL_SHAPES = 337,

        LOCATOR_BAR = 341,
    };
}  // namespace gc::protocol
