#include "MapColors.hpp"

namespace gc::world {
    namespace {
        constexpr MapColor GRASS{127, 178, 56};
        constexpr MapColor FOLIAGE{0, 124, 0};
        constexpr MapColor WATER{64, 64, 255};
        constexpr MapColor SAND{247, 233, 163};
        constexpr MapColor DIRT{151, 109, 77};
        constexpr MapColor PODZOL{129, 86, 49};
        constexpr MapColor STONE{112, 112, 112};
        constexpr MapColor DEEPSLATE{100, 100, 100};
        constexpr MapColor CLAY{164, 168, 184};
        constexpr MapColor WHITE{255, 255, 255};
        constexpr MapColor QUARTZ{255, 252, 245};
        constexpr MapColor BLACK{25, 25, 25};
        constexpr MapColor WOOD{143, 119, 72};
        constexpr MapColor BROWN{102, 76, 51};
        constexpr MapColor ORANGE{216, 127, 51};
        constexpr MapColor YELLOW{229, 229, 51};
        constexpr MapColor RED{153, 51, 51};
        constexpr MapColor BLUE{51, 76, 178};
        constexpr MapColor PURPLE{127, 63, 178};

        struct Rule {
            std::string_view part;  // шматок назви блока
            MapColor color;
        };

        // Перший, що підійшов, перемагає, тому точніші назви стоять вище: «dark_oak» перед «oak»
        constexpr Rule RULES[]{
                {"_leaves", FOLIAGE},
                {"short_grass", FOLIAGE},
                {"wheat", FOLIAGE},
                {"water", WATER},
                {"grass_block", GRASS},
                {"grass_path", DIRT},
                {"podzol", PODZOL},
                {"mycelium", PURPLE},
                {"dirt", DIRT},
                {"farmland", DIRT},
                {"red_sand", ORANGE},
                {"sand", SAND},  // і пісковик
                {"hardened_clay", ORANGE},
                {"clay", CLAY},
                {"snow", WHITE},
                {"gravel", STONE},
                {"netherrack", {112, 2, 0}},
                {"obsidian", BLACK},
                {"glowstone", SAND},
                {"sea_lantern", QUARTZ},

                {"deepslate", DEEPSLATE},
                {"_ore", STONE},
                {"stone", STONE},
                {"bedrock", STONE},
                {"furnace", STONE},
                {"ender_chest", STONE},
                {"brick_block", RED},
{"brick_stairs", RED},
                {"oxidized_copper", {22, 126, 134}},
                {"weathered_copper", {58, 142, 140}},
                {"exposed_copper", {135, 107, 98}},
                {"copper", ORANGE},
                {"iron", {167, 167, 167}},
                {"gold", {250, 238, 77}},
                {"diamond", {92, 219, 213}},
                {"white_wool", WHITE},
                {"red_wool", RED},
                {"blue_wool", BLUE},

                {"dark_oak", BROWN},
                {"pale_oak", QUARTZ},
                {"oak", WOOD},
                {"spruce", PODZOL},
                {"birch", SAND},
                {"poplar", SAND},
                {"jungle", DIRT},
                {"acacia", ORANGE},
                {"mangrove", RED},
                {"cherry", {209, 177, 161}},
                {"bamboo", YELLOW},
                {"crimson", {148, 63, 97}},
                {"warped", {58, 142, 140}},
                {"wooden_door", WOOD},
                {"trapdoor", WOOD},
                {"standing_sign", WOOD},
                {"chest", WOOD},
                {"crafting_table", WOOD},
                {"frame", WOOD},
                {"bookshelf", WOOD},
        };
    }  // namespace

    std::optional<MapColor> mapColor(std::string_view block) {
        for (const auto& [part, color] : RULES) {
            if (block.contains(part)) {
                return color;
            }
        }
        return std::nullopt;
    }
}  // namespace gc::world
