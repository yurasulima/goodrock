#include "StartGamePacket.hpp"

#include <cstdint>

#include "protocol/Constants.hpp"
#include "protocol/VanillaBlockDefinitions.hpp"

namespace gc::protocol {
    void StartGamePacket::write(BinaryWriter& w) const {
        w.varint(1);                                                                  // TODO: entity unique id
        w.varuint(1);                                                                 // TODO: entity runtime id
        w.varint(gameMode_);                                                          // player game mode
        w.vec3({.x = position_.x, .y = position_.y + EYE_HEIGHT, .z = position_.z});  // клієнт рахує від очей
        w.f32(pitch_);
        w.f32(yaw_);
        w.le(std::uint64_t{0});  // сід: чанки робить сервер, а справжнього краще не видавати, бо за ним шукають руду
        w.le(std::uint16_t{0});  // TODO: spawn biome type
        w.string("plains");
        w.varint(0);                                  // TODO: dimension: overworld
        w.varint(2);                                  // TODO: generator: flat
        w.varint(1);                                  // TODO: world game mode
        w.boolean(false);                             // TODO: hardcore
        w.varint(0);                                  // TODO: difficulty
        w.blockPos(SPAWN_X, WORLD_SPAWN_Y, SPAWN_Z);  // TODO: world spawn
        w.boolean(true);                              // TODO: achievements disabled
        w.varint(0);                                  // TODO: editor world type
        w.boolean(false);                             // TODO: created in editor
        w.boolean(false);                             // TODO: exported from editor
        w.u8(0);                                      // TODO: editor migration version
        w.varint(0);                                  // TODO: day cycle lock time
        w.varuint(0);                                 // TODO: education offer
        w.boolean(false);                             // TODO: education features
        w.string("");                                 // TODO: education product id
        w.f32(0);                                     // TODO: rain
        w.f32(0);                                     // TODO: lightning
        w.boolean(false);                             // TODO: platform locked content
        w.boolean(true);                              // TODO: multiplayer
        w.boolean(true);                              // TODO: LAN broadcast
        w.varint(0);                                  // TODO: XBL broadcast
        w.varint(0);                                  // TODO: platform broadcast
        w.boolean(true);                              // TODO: commands
        w.boolean(false);                             // TODO: texture pack required
        writeGameRules(w, rules_);
        w.le(std::uint32_t{0});  // TODO: experiments
        w.boolean(false);        // TODO: experiments toggled
        w.boolean(false);        // TODO: bonus chest
        w.boolean(false);        // TODO: start with map
        w.u8(1);                 // TODO: permission: member
        w.i32(CHUNK_RADIUS);
        w.boolean(false);        // TODO: locked behaviour pack
        w.boolean(false);        // TODO: locked texture pack
        w.boolean(false);        // TODO: from locked template
        w.boolean(false);        // TODO: MSA gamertags only
        w.boolean(false);        // TODO: from template
        w.boolean(false);        // TODO: template settings locked
        w.boolean(false);        // TODO: only V1 villagers
        w.boolean(false);        // TODO: persona disabled
        w.boolean(false);        // TODO: custom skins disabled
        w.boolean(false);        // TODO: emote chat muted
        w.string(GAME_VERSION);  // TODO: base game version
        w.i32(0);                // TODO: limited world width
        w.i32(0);                // TODO: limited world depth
        w.boolean(true);         // TODO: new nether
        w.string("");            // TODO: education resource: button
        w.string("");            // TODO: education resource: link
        w.boolean(false);        // TODO: no forced experimental gameplay
        w.u8(0);                 // TODO: chat restriction
        w.boolean(false);        // TODO: disable interactions
        w.varint(0);             // TODO: editor connection policy
        w.boolean(false);        // TODO: anonymous block drops
        w.string("goodcore");    // TODO: level id
        w.string("goodcore");    // TODO: world name
        w.string("");            // TODO: template content identity
        w.boolean(false);        // TODO: trial
        w.varint(0);             // TODO: rewind history size
        w.boolean(true);         // TODO: server-authoritative block breaking
        w.le(static_cast<std::uint64_t>(time_));
        w.varint(0);             // TODO: enchantment seed
        // без цих описів клієнт не знає вовняних, бетонних та інших нових блоків
        w.varuint(BLOCK_DEFINITION_COUNT);
        w.bytes(vanillaBlockDefinitions());
        w.string("");            // TODO: multiplayer correlation id
        w.boolean(true);         // TODO: server-authoritative inventory
        w.string(GAME_VERSION);
        w.u8(10);  // TODO: player property data: empty NBT compound
        w.string("");
        w.u8(0);
        w.le(std::uint64_t{0});  // TODO: block state checksum
        w.uuid({});              // TODO: world template id
        w.boolean(true);         // TODO: client-side generation
        w.boolean(true);         // TODO: block network IDs are hashes
        w.boolean(false);        // TODO: server-authoritative sound
        w.boolean(false);        // TODO: no server join information
        w.string("");            // TODO: server id
        w.string("");            // TODO: scenario id
        w.string("");            // TODO: world id
        w.string("");            // TODO: owner id
    }
}  // namespace gc::protocol
