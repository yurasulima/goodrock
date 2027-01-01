#include "ModRegistry.hpp"

#include <spdlog/spdlog.h>

#include <algorithm>
#include <exception>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

#include "game/mobs/Mobs.hpp"
#include "world/BlockStorage.hpp"
#include "world/block/BlockRegistry.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"

namespace gc::mod {
    namespace {
        // чанк очима мода: чужі координати просто пропускає
        class ModChunk final : public goodrock::Chunk {
        public:
            explicit ModChunk(world::Chunk& chunk) : chunk_{chunk} {}

            void setBlock(int x, int y, int z, goodrock::BlockId block) override {
                if (!isInside(x, y, z)) {
                    return;
                }
                chunk_.setBlock(x, y, z, block);
                if (chunk_.entity(x, y, z)) {
                    chunk_.removeEntity(world::Chunk::cellAt(x, y, z));  // тут щойно була табличка
                }
            }
            void setSign(int x, int y, int z, goodrock::BlockId sign, std::string_view text) override {
                if (isInside(x, y, z)) {
                    chunk_.setBlock(x, y, z, sign);
                    chunk_.setEntity(world::Chunk::cellAt(x, y, z), world::Sign{.slots = {}, .text = std::string{text}});
                }
            }
            void setFrame(int x, int y, int z, goodrock::BlockId frameBlock, std::string_view item,
                          goodrock::BlockId signBlock, std::string_view fallbackText) override {
                if (isInside(x, y, z)) {
                    chunk_.setBlock(x, y, z, frameBlock);
                    const auto* found = world::items().find(item);
                    world::ItemFrame frameEntity;
                    if (found) {
                        frameEntity.slots[0] = world::ItemStack{.id = found->id, .count = 1, .stackId = world::nextStackId()};
                    } else {
                        const auto* stick = world::items().find("minecraft:stick");
                        const std::int16_t stickId = stick ? stick->id : 323;
                        frameEntity.slots[0] = world::ItemStack{.id = stickId, .count = 1, .stackId = world::nextStackId()};
                    }
                    chunk_.setEntity(world::Chunk::cellAt(x, y, z), std::move(frameEntity));

                    if (!found && !fallbackText.empty() && signBlock != 0 && isInside(x, y, z - 1)) {
                        chunk_.setBlock(x, y, z - 1, signBlock);
                        chunk_.setEntity(world::Chunk::cellAt(x, y, z - 1),
                                         world::Sign{.slots = {}, .text = std::string{fallbackText}});
                    }
                }
            }
            void fill(int x, int z, int fromY, int toY, goodrock::BlockId block) override {
                for (int y = fromY; y <= toY; ++y) {
                    setBlock(x, y, z, block);
                }
            }

        private:
            static bool isInside(int x, int y, int z) {
                return x >= 0 && x < 16 && z >= 0 && z < 16 && world::Chunk::insideHeight(y);
            }

            world::Chunk& chunk_;
        };

        // Скрині, печі та інше, чому потрібні дані: без них скриня з генератора не відкриється
        void addEntities(world::Chunk& chunk, const world::BlockRegistry& types) {
            const auto create = [&types](std::int32_t hash) {
                const auto* block = types.find(hash);
                return block ? world::newEntity(types, *block) : std::nullopt;
            };
            for (int i = 0; i < world::Chunk::SUB_CHUNKS; ++i) {
                const auto& cube = chunk.subChunks()[static_cast<std::size_t>(i)];
                // палітра коротка, тож куби без таких блоків відпадають одразу
                if (std::ranges::none_of(cube.palette(), [&](std::int32_t hash) { return create(hash).has_value(); })) {
                    continue;
                }
                for (int cell = 0; cell < world::PalettedStorage::VOLUME; ++cell) {
                    const int x = cell & 15;
                    const int z = cell >> 4 & 15;
                    const int y = cell >> 8;
                    const int height = world::Chunk::MIN_Y + i * world::Chunk::SIZE + y;
                    if (auto entity = create(cube.get(x, y, z)); entity && !chunk.entity(x, height, z)) {
                        chunk.setEntity(world::Chunk::cellAt(x, height, z), std::move(*entity));
                    }
                }
            }
        }

        // Генератор мода у вигляді звичайного генератора ядра.
        // Тримає бібліотеку відкритою, бо код генератора лежить у ній; порядок полів важливий
        class ModGenerator final : public world::Generator {
        public:
            ModGenerator(std::shared_ptr<void> library, std::shared_ptr<const world::BlockRegistry> blocks,
                         std::unique_ptr<goodrock::Generator> generator)
                : library_{std::move(library)}, blocks_{std::move(blocks)}, generator_{std::move(generator)} {}

            world::Chunk generate(int cx, int cz) const override {
                world::Chunk chunk{world::airBlock()};
                ModChunk view{chunk};
                try {
                    generator_->generate(view, cx, cz);
                } catch (const std::exception& e) {
                    spdlog::error("генератор не впорався з чанком {} {}: {}", cx, cz, e.what());
                }
                addEntities(chunk, *blocks_);
                return chunk;
            }
            int surfaceHeight(int x, int z) const override {
                return generator_->surfaceHeight(x, z);
            }
            core::BlockPos spawn() const override {
                const auto [x, y, z] = generator_->spawn();
                return {x, y, z};
            }
            bool keepsChanges() const override {
                return generator_->keepsChanges();
            }

        private:
            std::shared_ptr<void> library_;
            std::shared_ptr<const world::BlockRegistry> blocks_;
            std::unique_ptr<goodrock::Generator> generator_;
        };

        // створює генератор мода; порядок полів важливий з тієї самої причини
        struct ModFactory {
            std::shared_ptr<void> library;
            std::shared_ptr<const world::BlockRegistry> blocks;
            goodrock::GeneratorFactory make;

            std::shared_ptr<const world::Generator> operator()(std::uint32_t seed) const {
                auto generator = make(seed);
                if (!generator) {
                    throw std::runtime_error("мод не створив генератор");
                }
                return std::make_shared<ModGenerator>(library, blocks, std::move(generator));
            }
        };

        class ModRegistry final : public goodrock::Registry {
        public:
            ModRegistry(std::shared_ptr<void> library, std::shared_ptr<const world::BlockRegistry> blocks,
                        world::Generators& generators)
                : library_{std::move(library)}, blocks_{std::move(blocks)}, generators_{generators} {}

            goodrock::BlockId block(std::string_view name) const override {
                return find(name).hash;
            }
            goodrock::BlockId block(std::string_view name,
                                    std::initializer_list<goodrock::BlockState> states) const override {
                const auto* found = &find(name);
                for (const auto& [key, value] : states) {
                    const auto hash = std::visit(
                            [&](auto wanted) { return blocks_->with(*found, {{.key = key, .value = wanted}}); }, value);
                    found = blocks_->find(hash);
                }
                return found->hash;
            }
            bool hasBlock(std::string_view name) const override {
                return blocks_->find(name) != nullptr;
            }
            bool hasMob(std::string_view name) const override {
                return !game::mobs().find(name).empty();
            }
            bool hasItem(std::string_view name) const override {
                return world::items().find(name) != nullptr;
            }
            void addGenerator(std::string_view name, goodrock::GeneratorFactory make) override {
                generators_.add(std::string{name}, ModFactory{library_, blocks_, std::move(make)});
            }

        private:
            const world::Block& find(std::string_view name) const {
                const auto* found = blocks_->find(name);
                if (!found) {
                    throw std::invalid_argument("немає блока " + std::string{name});
                }
                return *found;
            }

            std::shared_ptr<void> library_;
            std::shared_ptr<const world::BlockRegistry> blocks_;
            world::Generators& generators_;
        };
    }  // namespace

    std::vector<LoadedMod> registerMods(std::vector<LoadedMod> mods, world::Generators& generators) {
        const auto blocks = std::make_shared<const world::BlockRegistry>(world::vanillaBlocks());
        std::vector<LoadedMod> registered;
        for (auto& loaded : mods) {
            try {
                ModRegistry registry{loaded.library, blocks, generators};
                loaded.mod->onLoad(registry);
            } catch (const std::exception& e) {
                spdlog::error("мод {} пропущено: {}", loaded.name, e.what());
                continue;
            }
            registered.push_back(std::move(loaded));
        }
        return registered;
    }
}  // namespace gc::mod
