#pragma once

#include <cstdint>
#include <vector>

#include "Generator.hpp"
#include "Trees.hpp"
#include "world/Chunk.hpp"

namespace gc::world {
    // Невисокі пагорби з озерами, біля спавну рівно
    class HillsGenerator : public Generator {
    public:
        explicit HillsGenerator(std::uint32_t seed = 111) : seed_{seed} {}

        Chunk generate(int cx, int cz) const override;
        int surfaceHeight(int x, int z) const override;
        core::BlockPos spawn() const override {
            return {8, 18, 8};
        }

    private:
        // дерева, стовбури яких стоять у цьому чанку; крони можуть заходити до сусідів
        std::vector<Tree> treesOf(int cx, int cz) const;
        std::uint32_t seed_;
    };
}  // namespace gc::world
