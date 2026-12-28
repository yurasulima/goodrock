#include "ModRegistry.hpp"

#include <spdlog/spdlog.h>

#include <exception>
#include <stdexcept>
#include <string>
#include <utility>

#include "world/block/BlockRegistry.hpp"
#include "world/block/Blocks.hpp"

namespace gc::mod {
    namespace {
        // чанк очима мода: чужі координати просто пропускає
        class ModChunk final : public goodrock::Chunk {
        public:
            explicit ModChunk(world::Chunk& chunk) : chunk_{chunk} {}

            void setBlock(int x, int y, int z, goodrock::BlockId block) override {
                if (x >= 0 && x < 16 && z >= 0 && z < 16 && world::Chunk::insideHeight(y)) {
                    chunk_.setBlock(x, y, z, block);
                }
            }
            void fill(int x, int z, int fromY, int toY, goodrock::BlockId block) override {
                for (int y = fromY; y <= toY; ++y) {
                    setBlock(x, y, z, block);
                }
            }

        private:
            world::Chunk& chunk_;
        };

        // Генератор мода у вигляді звичайного генератора ядра.
        // Тримає бібліотеку відкритою, бо код генератора лежить у ній; порядок полів важливий
        class ModGenerator final : public world::Generator {
        public:
            ModGenerator(std::shared_ptr<void> library, std::unique_ptr<goodrock::Generator> generator)
                : library_{std::move(library)}, generator_{std::move(generator)} {}

            world::Chunk generate(int cx, int cz) const override {
                world::Chunk chunk{world::airBlock()};
                ModChunk view{chunk};
                try {
                    generator_->generate(view, cx, cz);
                } catch (const std::exception& e) {
                    spdlog::error("генератор не впорався з чанком {} {}: {}", cx, cz, e.what());
                }
                return chunk;
            }
            int surfaceHeight(int x, int z) const override {
                return generator_->surfaceHeight(x, z);
            }
            core::BlockPos spawn() const override {
                const auto [x, y, z] = generator_->spawn();
                return {x, y, z};
            }

        private:
            std::shared_ptr<void> library_;
            std::unique_ptr<goodrock::Generator> generator_;
        };

        // створює генератор мода; порядок полів важливий з тієї самої причини
        struct ModFactory {
            std::shared_ptr<void> library;
            goodrock::GeneratorFactory make;

            std::shared_ptr<const world::Generator> operator()(std::uint32_t seed) const {
                auto generator = make(seed);
                if (!generator) {
                    throw std::runtime_error("мод не створив генератор");
                }
                return std::make_shared<ModGenerator>(library, std::move(generator));
            }
        };

        class ModRegistry final : public goodrock::Registry {
        public:
            ModRegistry(std::shared_ptr<void> library, const world::BlockRegistry& blocks,
                        world::Generators& generators)
                : library_{std::move(library)}, blocks_{blocks}, generators_{generators} {}

            goodrock::BlockId block(std::string_view name) const override {
                const auto* found = blocks_.find(name);
                if (!found) {
                    throw std::invalid_argument("немає блока " + std::string{name});
                }
                return found->hash;
            }
            void addGenerator(std::string_view name, goodrock::GeneratorFactory make) override {
                generators_.add(std::string{name}, ModFactory{library_, std::move(make)});
            }

        private:
            std::shared_ptr<void> library_;
            const world::BlockRegistry& blocks_;
            world::Generators& generators_;
        };
    }  // namespace

    std::vector<LoadedMod> registerMods(std::vector<LoadedMod> mods, world::Generators& generators) {
        const auto blocks = world::vanillaBlocks();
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
