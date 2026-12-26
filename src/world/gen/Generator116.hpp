#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "Biomes116.hpp"
#include "Generator.hpp"
#include "Noise.hpp"

namespace gc::world {
    class BlockBiomes;

    // Рельєф Java 1.16: ті самі гори, рівнини, річки й океани, що й там за того самого сіду.
    // Під нулем, де в 1.16 світ закінчувався, глибинний сланець до -64
    class Generator116 : public Generator {
    public:
        explicit Generator116(std::uint32_t seed);

        Chunk generate(int cx, int cz) const override;
        int surfaceHeight(int x, int z) const override;
        core::BlockPos spawn() const override {
            return spawn_;
        }

        // Щільність у вузлах сітки: вузол через кожні 4 блоки вшир і 8 угору.
        // Більше нуля: камінь, інакше повітря або вода
        static constexpr int NODES_Y = 33;
        using Column = std::array<double, NODES_Y>;

        // спільна для всієї висоти основа рельєфу; відкрита для тестів
        double blendedNoise(int nodeX, int nodeY, int nodeZ) const;

    private:
        // як щільність падає з висотою в одному стовпці вузлів, без шуму
        struct Slope {
            double steepness, height;

            double pull(int nodeY) const {
                const double fall = steepness * (1. - nodeY / 16. - 0.46875 + height);
                return fall > 0. ? fall * 4. : fall;
            }
        };
        Slope slopeAt(const BiomeGrid& biomes, int nodeX, int nodeZ) const;
        // квадрат side x side стовпців вузлів
        std::vector<Column> nodeColumns(const BiomeGrid& biomes, int firstX, int firstZ, int side) const;
        double heightOffset(int nodeX, int nodeZ) const;
        double soilNoise(int x, int z) const;
        void plantTrees(Chunk& chunk, int cx, int cz, const BlockBiomes& biomes,
                        const std::vector<Column>& nodes) const;
        core::BlockPos findSpawn() const;

        std::uint32_t seed_;
        BiomeMap116 biomes_;
        // порядок важливий: усі шуми беруть числа по черзі з одного JavaRandom
        std::vector<PerlinNoise> low_, high_, choice_;
        std::vector<SimplexNoise> soil_;
        std::vector<PerlinNoise> offset_;
        core::BlockPos spawn_;
    };
}  // namespace gc::world
