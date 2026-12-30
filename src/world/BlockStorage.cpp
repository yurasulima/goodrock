#include "BlockStorage.hpp"

#include <utility>
#include <algorithm>
#include <bit>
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

    std::int32_t BlockStorage::getLiquid(int x, int y, int z) const {
        const auto* found = Chunk::insideHeight(y) ? chunk(x >> 4, z >> 4) : nullptr;
        return found ? found->getLiquid(x & 15, y, z & 15) : airBlock();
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

        const auto oldLiquid = chunk.getLiquid(x & 15, y, z & 15);
        auto liquid = airBlock();
        if (block == airBlock() && oldLiquid != airBlock()) {
            block = oldLiquid;  // блок зламали, вода лишилася
        } else if (isWaterloggable(block)) {
            liquid = before == blocks::WATER.hash ? before : oldLiquid;
        }
        chunk.setLiquid(x & 15, y, z & 15, liquid);

        chunk.setBlock(x & 15, y, z & 15, block);
        updateEntity(chunk, Chunk::cellAt(x & 15, y, z & 15), before, block);
        changes_.push_back({.x = x, .y = y, .z = z, .block = block});
        if (liquid != oldLiquid) {
            changes_.push_back({.x = x, .y = y, .z = z, .block = liquid, .layer = 1});
        }
        touched_.push_back({.x = x, .y = y, .z = z});
        modified_.insert(it->first);
        if (hasRandomTicks(block)) {
            randomTickCubes_[it->first] |= 1u << ((y - Chunk::MIN_Y) / Chunk::SIZE);
        }
        return true;
    }

    bool BlockStorage::setLiquid(int x, int y, int z, std::int32_t liquid) {
        // поза чанками getBlock каже «повітря», а воно води не тримає
        if (!isWaterloggable(getBlock(x, y, z)) || getLiquid(x, y, z) == liquid) {
            return false;
        }
        const auto id = key(x >> 4, z >> 4);
        chunks_.at(id).setLiquid(x & 15, y, z & 15, liquid);
        changes_.push_back({.x = x, .y = y, .z = z, .block = liquid, .layer = 1});
        touched_.push_back({.x = x, .y = y, .z = z});
        modified_.insert(id);
        return true;
    }

    void BlockStorage::findFlowing(int cx, int cz) {
        const auto isFlowing = [&](std::int32_t block) {
            const auto* found = types_.find(block);
            return found && types_.has<Liquid>(*found) && found->index != 0;  // 0 це джерело, воно й так на місці
        };
        const auto look = [&](int chunkX, int chunkZ, int fromX, int toX, int fromZ, int toZ) {
            const auto* found = chunk(chunkX, chunkZ);
            for (int i = 0; found && i < Chunk::SUB_CHUNKS; ++i) {
                const auto& cube = found->subChunks()[static_cast<std::size_t>(i)];
                if (std::ranges::none_of(cube.palette(), isFlowing)) {
                    continue;
                }
                for (int x = fromX; x <= toX; ++x) {
                    for (int z = fromZ; z <= toZ; ++z) {
                        for (int y = 0; y < Chunk::SIZE; ++y) {
                            if (isFlowing(cube.get(x, y, z))) {
                                touched_.push_back({.x = chunkX * Chunk::SIZE + x,
                                                    .y = Chunk::MIN_Y + i * Chunk::SIZE + y,
                                                    .z = chunkZ * Chunk::SIZE + z});
                            }
                        }
                    }
                }
            }
        };
        constexpr int LAST = Chunk::SIZE - 1;
        look(cx, cz, 0, LAST, 0, LAST);
        // у сусідів лише край до нас: течія могла впертися в чанк, якого ще не було
        look(cx - 1, cz, LAST, LAST, 0, LAST);
        look(cx + 1, cz, 0, 0, 0, LAST);
        look(cx, cz - 1, 0, LAST, LAST, LAST);
        look(cx, cz + 1, 0, LAST, 0, 0);
    }

    bool BlockStorage::isWaterloggable(std::int32_t block) const {
        const auto* found = types_.find(block);
        return found && (types_.has<Waterloggable>(*found) || types_.has<Door>(*found) || types_.has<Trapdoor>(*found));
    }

    bool BlockStorage::hasRandomTicks(std::int32_t block) const {
        const auto* found = types_.find(block);
        return found && types_.has<RandomTicks>(*found);
    }

    void BlockStorage::findRandomTicks(int cx, int cz, const Chunk& chunk) {
        std::uint32_t cubes = 0;
        for (int i = 0; i < Chunk::SUB_CHUNKS; ++i) {
            // палітра це список видів у кубі, тож усі 4096 блоків перебирати не треба
            const auto& palette = chunk.subChunks()[i].palette();
            if (std::ranges::any_of(palette, [this](std::int32_t block) { return hasRandomTicks(block); })) {
                cubes |= 1u << i;
            }
        }
        if (cubes != 0) {
            randomTickCubes_[key(cx, cz)] = cubes;
        }
    }
    namespace {
        constexpr int RANDOM_TICKS = 3;  // скільки блоків куба пробуємо щотіка
    }
    std::vector<core::BlockPos> BlockStorage::pickRandomTicks(std::mt19937& random) {
        std::vector<core::BlockPos> picked;
        for (auto it = randomTickCubes_.begin(); it != randomTickCubes_.end();) {
            const auto [id, cubes] = *it;
            const auto found = chunks_.find(id);
            if (found == chunks_.end()) {
                it = randomTickCubes_.erase(it);  // чанк вивантажили
                continue;
            }
            const int cx = static_cast<std::int32_t>(id >> 32);
            const int cz = static_cast<std::int32_t>(id);
            for (int i = 0; i < Chunk::SUB_CHUNKS; ++i) {
                if ((cubes >> i & 1) == 0) {
                    continue;
                }
                for (int attempt = 0; attempt < RANDOM_TICKS; ++attempt) {
                    const auto number = random();
                    const int x = number & 15;
                    const int y = number >> 4 & 15;
                    const int z = number >> 8 & 15;
                    if (hasRandomTicks(found->second.subChunks()[i].get(x, y, z))) {
                        picked.push_back({.x = cx * Chunk::SIZE + x, .y = Chunk::MIN_Y + i * Chunk::SIZE + y, .z = cz * Chunk::SIZE + z});
                    }
                }
            }
            ++it;
        }
        return picked;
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
        if (auto entity = now ? newEntity(types_, *now) : std::nullopt) {
            chunk.setEntity(cell, std::move(*entity));
        }
    }

    std::optional<BlockEntity> newEntity(const BlockRegistry& types, const Block& block) {
        if (const auto* holds = types.get<Holds>(block)) {
            return Container{std::vector<ItemStack>(static_cast<std::size_t>(holds->slots))};
        }
        if (types.has<Smelter>(block)) {
            return Furnace{};
        }
        if (types.has<HoldsPersonal>(block)) {
            return EnderChest{};
        }
        if (types.has<Displays>(block)) {
            return ItemFrame{};
        }
        if (types.has<HoldsText>(block)) {
            return Sign{};
        }
        return std::nullopt;
    }

    StorageUsage BlockStorage::usage() const {
        StorageUsage usage{.modified = modified_.size(), .saving = saving_.size()};
        for (const auto& [id, chunk] : chunks_) {
            usage.memory += sizeof(chunk) + chunk.entities().capacity() * sizeof(PlacedBlockEntity);
            usage.cubes += chunk.subChunks().size();
            usage.liquids += chunk.liquids().size();
            usage.entities += chunk.entities().size();
            for (const auto& cube : chunk.subChunks()) {
                usage.memory += cube.memory();
                usage.uniform += cube.bits() == 0 ? 1 : 0;
            }
            for (const auto& [number, cube] : chunk.liquids()) {
                usage.memory += cube.memory();
            }
        }
        for (const auto& [id, cubes] : randomTickCubes_) {
            usage.randomTicks += static_cast<std::size_t>(std::popcount(cubes));
        }
        return usage;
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
