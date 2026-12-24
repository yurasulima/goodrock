#include "FlatGenerator.hpp"


#include "Chunk.hpp"
#include "world/block/Blocks.hpp"

namespace gc::world {



    Chunk generateChunk(int /*cx*/, int /*cz*/) {
        return makeFlatChunk();
    }
    Chunk makeFlatChunk() {
        Chunk chunk{airBlock()};
        const auto stone = blockHash("minecraft:stone");
        const auto dirt = blockHash("minecraft:dirt");
        const auto grass = blockHash("minecraft:grass_block");
        for (int x = 0; x < Chunk::SIZE; ++x) {
            for (int z = 0; z < Chunk::SIZE; ++z) {
                for (int y = 0; y < 12; ++y) {
                    chunk.setBlock(x, y, z, stone);
                }
                for (int y = 12; y < 15; ++y) {
                    chunk.setBlock(x, y, z, dirt);
                }
                chunk.setBlock(x, 15, z, grass);
            }
        }
        return chunk;
    }

    const std::vector<std::uint8_t>& flatChunkPayload() {
        static const auto payload = makeFlatChunk().serialize();
        return payload;
    }


}  // namespace gc::world
