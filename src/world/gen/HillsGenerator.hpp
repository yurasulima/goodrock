#pragma once

#include <cstdint>

#include "Generator.hpp"
#include "world/Chunk.hpp"

namespace gc::world {
    // Пагорби з озерами, зрідка високі схили з річками; біля спавну рівно
    class HillsGenerator : public Generator {
    public:
        explicit HillsGenerator(std::uint32_t seed = 111) : seed_{seed} {}

        Chunk generate(int cx, int cz) const override;
        int surfaceHeight(int x, int z) const override;
        core::BlockPos spawn() const override {
            return {8, 18, 8};
        }

    private:
        std::uint32_t seed_;
    };
}  // namespace gc::world
