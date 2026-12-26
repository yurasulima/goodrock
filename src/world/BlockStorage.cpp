#include "BlockStorage.hpp"

#include <utility>

#include "block/Blocks.hpp"

namespace gc::world {
    BlockStorage::BlockStorage(int radius, const ChunkSource& source) {
        for (int cx = -radius; cx <= radius; ++cx) {
            for (int cz = -radius; cz <= radius; ++cz) {
                insert(cx, cz, source.load(cx, cz));
            }
        }
    }

    std::int32_t BlockStorage::getBlock(int x, int y, int z) const {
        if (!Chunk::insideHeight(y)) {
            return airBlock();
        }
        const auto it = chunks_.find(key(x >> 4, z >> 4));
        if (it == chunks_.end()) {
            return airBlock();
        }
        return it->second.getBlock(x & 15, y, z & 15);
    }

    bool BlockStorage::setBlock(int x, int y, int z, std::int32_t block) {
        if (!Chunk::insideHeight(y)) {
            return false;
        }
        const auto it = chunks_.find(key(x >> 4, z >> 4));
        if (it == chunks_.end()) {
            return false;
        }
        auto& chunk = it->second;
        const auto before = chunk.getBlock(x & 15, y, z & 15);
        chunk.setBlock(x & 15, y, z & 15, block);
        updateEntity(chunk, Chunk::cellAt(x & 15, y, z & 15), before, block);
        changes_.push_back({.x = x, .y = y, .z = z, .block = block});
        modified_.insert(it->first);
        return true;
    }
    const BlockEntity* BlockStorage::entity(int x, int y, int z) const {
        const auto* found = Chunk::insideHeight(y) ? chunk(x >> 4, z >> 4) : nullptr;
        return found ? found->entity(x & 15, y, z & 15) : nullptr;
    }

    BlockEntity* BlockStorage::editEntity(int x, int y, int z) {
        const auto it = Chunk::insideHeight(y) ? chunks_.find(key(x >> 4, z >> 4)) : chunks_.end();
        auto* found = it == chunks_.end() ? nullptr : it->second.entity(x & 15, y, z & 15);
        if (found) {
            modified_.insert(it->first);
        }
        return found;
    }

    void BlockStorage::updateEntity(Chunk& chunk, std::uint32_t cell, std::int32_t before, std::int32_t after) const {
        const auto* old = types_.find(before);
        const auto* now = types_.find(after);
        if (old && now && old->type == now->type) {
            return;  // той самий блок в іншому стані: дані лишаються
        }
        const auto* smelter = now ? types_.get<Smelter>(*now) : nullptr;
        const auto* oldSmelter = old ? types_.get<Smelter>(*old) : nullptr;
        if (smelter && oldSmelter && *smelter == *oldSmelter) {
            return;  // піч розпалили або вона згасла
        }
        chunk.removeEntity(cell);
        if (const auto* holds = now ? types_.get<Holds>(*now) : nullptr) {
            chunk.setEntity(cell, Container{std::vector<ItemStack>(static_cast<std::size_t>(holds->slots))});
        } else if (smelter) {
            chunk.setEntity(cell, Furnace{});
        }
    }
    std::vector<ChunkCopy> BlockStorage::beginSave() {
        saving_ = std::exchange(modified_, {});
        std::vector<ChunkCopy> copies;
        for (const auto id : saving_) {
            const int cx = static_cast<std::int32_t>(id >> 32);
            const int cz = static_cast<std::int32_t>(id);
            copies.push_back({.cx = cx, .cz = cz, .chunk = chunks_.at(id)});
        }
        return copies;
    }

    void BlockStorage::endSave(bool ok) {
        if (!ok) {
            modified_.merge(saving_);  // спробуємо ще раз
        }
        saving_.clear();
    }
}  // namespace gc::world
