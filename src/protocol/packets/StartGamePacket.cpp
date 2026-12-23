#include "StartGamePacket.hpp"

#include <cstdint>

#include "protocol/Constants.hpp"

namespace gc::protocol {

    void StartGamePacket::write(BinaryWriter& w) const {
        w.varint(1);   // entity unique id
        w.varuint(1);  // entity runtime id
        w.varint(1);   // player game mode: creative
        w.vec3({static_cast<float>(SPAWN_X), static_cast<float>(PLAYER_SPAWN_Y), static_cast<float>(SPAWN_Z)});
        w.f32(0);                  // pitch
        w.f32(0);                  // yaw
        w.le(std::uint64_t{111});  // seed
        w.le(std::uint16_t{0});    // spawn biome type
        w.string("plains");
        w.varint(0);                                  // dimension: overworld
        w.varint(2);                                  // generator: flat
        w.varint(1);                                  // world game mode
        w.boolean(false);                             // hardcore
        w.varint(0);                                  // difficulty
        w.blockPos(SPAWN_X, WORLD_SPAWN_Y, SPAWN_Z);  // world spawn
        w.boolean(true);                              // achievements disabled
        w.varint(0);                                  // editor world type
        w.boolean(false);                             // created in editor
        w.boolean(false);                             // exported from editor
        w.u8(0);                                      // editor migration version
        w.varint(0);                                  // day cycle lock time
        w.varuint(0);                                 // education offer
        w.boolean(false);                             // education features
        w.string("");                                 // education product id
        w.f32(0);                                     // rain
        w.f32(0);                                     // lightning
        w.boolean(false);                             // platform locked content
        w.boolean(true);                              // multiplayer
        w.boolean(true);                              // LAN broadcast
        w.varint(0);                                  // XBL broadcast
        w.varint(0);                                  // platform broadcast
        w.boolean(true);                              // commands
        w.boolean(false);                             // texture pack required
        w.varuint(0);                                 // game rules
        w.le(std::uint32_t{0});                       // experiments
        w.boolean(false);                             // experiments toggled
        w.boolean(false);                             // bonus chest
        w.boolean(false);                             // start with map
        w.u8(1);                                      // permission: member
        w.i32(CHUNK_RADIUS);
        w.boolean(false);        // locked behaviour pack
        w.boolean(false);        // locked texture pack
        w.boolean(false);        // from locked template
        w.boolean(false);        // MSA gamertags only
        w.boolean(false);        // from template
        w.boolean(false);        // template settings locked
        w.boolean(false);        // only V1 villagers
        w.boolean(false);        // persona disabled
        w.boolean(false);        // custom skins disabled
        w.boolean(false);        // emote chat muted
        w.string(GAME_VERSION);  // base game version
        w.i32(0);                // limited world width
        w.i32(0);                // limited world depth
        w.boolean(true);         // new nether
        w.string("");            // education resource: button
        w.string("");            // education resource: link
        w.boolean(false);        // no forced experimental gameplay
        w.u8(0);                 // chat restriction
        w.boolean(false);        // disable interactions
        w.varint(0);             // editor connection policy
        w.boolean(false);        // anonymous block drops
        w.string("goodcore");    // level id
        w.string("goodcore");    // world name
        w.string("");            // template content identity
        w.boolean(false);        // trial
        w.varint(0);             // rewind history size
        w.boolean(true);         // server-authoritative block breaking
        w.le(std::uint64_t{0});  // time
        w.varint(0);             // enchantment seed
        w.varuint(0);            // custom blocks
        w.string("");            // multiplayer correlation id
        w.boolean(true);         // server-authoritative inventory
        w.string(GAME_VERSION);
        w.u8(10);  // player property data: empty NBT compound
        w.string("");
        w.u8(0);
        w.le(std::uint64_t{0});  // block state checksum
        w.uuid({});              // world template id
        w.boolean(true);         // client-side generation
        w.boolean(true);         // block network IDs are hashes
        w.boolean(false);        // server-authoritative sound
        w.boolean(false);        // no server join information
        w.string("");            // server id
        w.string("");            // scenario id
        w.string("");            // world id
        w.string("");            // owner id
    }

}  // namespace gc::protocol