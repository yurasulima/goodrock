#include <goodcore/protocol/spawn.hpp>

#include <string_view>

namespace goodcore::protocol {
namespace {

constexpr std::int32_t chunk_radius = 4;
constexpr std::string_view game_version = "1.26.60";

Packet packet(std::uint32_t id, const BinaryWriter& w) { return {id, w.data()}; }

void block_pos(BinaryWriter& w, int x, int y, int z) {
    w.varint(x);
    w.varint(y);
    w.varint(z);
}

// With block network ID hashes: FNV-1a of the block state as little-endian NBT.
std::int32_t block_hash(std::string_view name) {
    BinaryWriter w;
    auto key = [&w](std::uint8_t type, std::string_view s) {
        w.u8(type);
        w.le(static_cast<std::uint16_t>(s.size()));
        for (char c : s) w.u8(static_cast<std::uint8_t>(c));
    };
    key(10, "");  // root compound
    key(8, "name");
    w.le(static_cast<std::uint16_t>(name.size()));
    for (char c : name) w.u8(static_cast<std::uint8_t>(c));
    key(10, "states");
    w.u8(0);  // end states
    w.u8(0);  // end root

    std::uint32_t hash = 0x811c9dc5;
    for (auto byte : w.data()) hash = (hash ^ byte) * 0x01000193;
    return static_cast<std::int32_t>(hash);
}

Packet jigsaw_structure_data() {
    BinaryWriter w;
    w.u8(10);  // network NBT: root compound with empty name
    w.string("");
    for (std::string_view name : {"processors", "template_pools", "jigsaws", "structure_sets"}) {
        w.u8(9);  // list
        w.string(name);
        w.u8(10);  // of compounds
        w.varint(0);
    }
    w.u8(0);
    return packet(313, w);
}

Packet voxel_shapes() {
    BinaryWriter w;
    w.varuint(0);  // shapes
    w.varuint(0);  // names
    w.le(std::uint16_t{0});
    return packet(337, w);
}

// Field order matters: every field must be present.
Packet start_game() {
    BinaryWriter w;
    w.varint(1);   // entity unique id
    w.varuint(1);  // entity runtime id
    w.varint(1);   // player game mode: creative
    w.vec3({8.0f, 18.0f, 8.0f});
    w.f32(0);  // pitch
    w.f32(0);  // yaw
    w.le(std::uint64_t{0});  // seed
    w.le(std::uint16_t{0});  // spawn biome type
    w.string("plains");
    w.varint(0);  // dimension: overworld
    w.varint(2);  // generator: flat
    w.varint(1);  // world game mode
    w.boolean(false);  // hardcore
    w.varint(0);       // difficulty
    block_pos(w, 8, 16, 8);  // world spawn
    w.boolean(true);   // achievements disabled
    w.varint(0);       // editor world type
    w.boolean(false);  // created in editor
    w.boolean(false);  // exported from editor
    w.u8(0);           // editor migration version
    w.varint(0);       // day cycle lock time
    w.varuint(0);      // education offer
    w.boolean(false);  // education features
    w.string("");      // education product id
    w.f32(0);          // rain
    w.f32(0);          // lightning
    w.boolean(false);  // platform locked content
    w.boolean(true);   // multiplayer
    w.boolean(true);   // LAN broadcast
    w.varint(0);       // XBL broadcast
    w.varint(0);       // platform broadcast
    w.boolean(true);   // commands
    w.boolean(false);  // texture pack required
    w.varuint(0);      // game rules
    w.le(std::uint32_t{0});  // experiments
    w.boolean(false);  // experiments toggled
    w.boolean(false);  // bonus chest
    w.boolean(false);  // start with map
    w.u8(1);           // permission: member
    w.i32(chunk_radius);
    w.boolean(false);  // locked behaviour pack
    w.boolean(false);  // locked texture pack
    w.boolean(false);  // from locked template
    w.boolean(false);  // MSA gamertags only
    w.boolean(false);  // from template
    w.boolean(false);  // template settings locked
    w.boolean(false);  // only V1 villagers
    w.boolean(false);  // persona disabled
    w.boolean(false);  // custom skins disabled
    w.boolean(false);  // emote chat muted
    w.string(game_version);  // base game version
    w.i32(0);          // limited world width
    w.i32(0);          // limited world depth
    w.boolean(true);   // new nether
    w.string("");      // education resource: button
    w.string("");      // education resource: link
    w.boolean(false);  // no forced experimental gameplay
    w.u8(0);           // chat restriction
    w.boolean(false);  // disable interactions
    w.varint(0);       // editor connection policy
    w.boolean(false);  // anonymous block drops
    w.string("goodcore");  // level id
    w.string("goodcore");  // world name
    w.string("");          // template content identity
    w.boolean(false);      // trial
    w.varint(0);           // rewind history size
    w.boolean(true);       // server-authoritative block breaking
    w.le(std::uint64_t{0});  // time
    w.varint(0);             // enchantment seed
    w.varuint(0);            // custom blocks
    w.string("");            // multiplayer correlation id
    w.boolean(true);         // server-authoritative inventory
    w.string(game_version);
    w.u8(10);  // player property data: empty NBT compound
    w.string("");
    w.u8(0);
    w.le(std::uint64_t{0});  // block state checksum
    w.uuid({});              // world template id
    w.boolean(false);        // client-side generation
    w.boolean(true);         // block network IDs are hashes
    w.boolean(false);        // server-authoritative sound
    w.boolean(false);        // no server join information
    w.string("");            // server id
    w.string("");            // scenario id
    w.string("");            // world id
    w.string("");            // owner id
    return packet(11, w);
}

// Sub-chunks -4..-1 are empty, sub-chunk 0 (y 0..15) is solid stone.
std::vector<std::uint8_t> chunk_payload() {
    BinaryWriter w;
    for (int y = -4; y < 0; ++y) {
        w.u8(9);  // version
        w.u8(0);  // no block storages
        w.u8(static_cast<std::uint8_t>(y));
    }
    w.u8(9);
    w.u8(1);  // one storage
    w.u8(0);  // y index
    w.u8(1);  // 0 bits per block, runtime palette
    w.varint(block_hash("minecraft:stone"));

    w.u8(1);      // biomes, first section: single value
    w.varint(1);  // plains
    for (int i = 1; i < 24; ++i) w.u8(0xff);  // same as previous
    w.u8(0);  // border blocks
    return w.data();
}

}  // namespace

std::vector<Packet> start_game_packets() {
    BinaryWriter items;
    items.varuint(0);  // empty item registry for now
    return {jigsaw_structure_data(), voxel_shapes(), start_game(), packet(162, items)};
}

std::vector<Packet> spawn_packets() {
    std::vector<Packet> out;

    BinaryWriter radius;
    radius.varint(chunk_radius);
    out.push_back(packet(70, radius));

    BinaryWriter publisher;
    block_pos(publisher, 8, 18, 8);
    publisher.varuint(chunk_radius * 16);
    publisher.le(std::uint32_t{0});
    out.push_back(packet(121, publisher));

    const auto payload = chunk_payload();
    for (int x = -chunk_radius; x <= chunk_radius; ++x) {
        for (int z = -chunk_radius; z <= chunk_radius; ++z) {
            BinaryWriter chunk;
            chunk.varint(x);
            chunk.varint(z);
            chunk.varint(0);       // dimension
            chunk.varuint(5);      // sub-chunk count
            chunk.boolean(false);  // no sub-chunk limit
            chunk.boolean(false);  // no blob cache
            chunk.varuint(0);      // blob hashes
            chunk.varuint(payload.size());
            chunk.bytes(payload);
            chunk.boolean(false);  // client biome update
            out.push_back(packet(58, chunk));
        }
    }

    BinaryWriter status;
    status.i32_be(3);  // PlayerSpawn
    out.push_back(packet(2, status));

    BinaryWriter creative;
    creative.varuint(0);  // groups
    creative.varuint(0);  // items
    out.push_back(packet(145, creative));
    return out;
}

}  // namespace goodcore::protocol
