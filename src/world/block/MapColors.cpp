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
                {"cherry_leaves", {242, 127, 165}},
                {"red_poplar_leaves", RED},
                {"orange_poplar_leaves", ORANGE},
                {"yellow_poplar_leaves", YELLOW},
                {"_leaves", FOLIAGE},
                {"_sapling", FOLIAGE},
{"portal", PURPLE},
                {"propagule", FOLIAGE},
                {"azalea", FOLIAGE},
                {"mangrove_roots", PODZOL},
                {"nether_wart", {112, 2, 0}},
                {"warped_wart", {20, 180, 133}},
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

                {"blackstone", BLACK},
                {"end_brick", SAND},
                {"end_stone", SAND},
                {"nether_brick", {112, 2, 0}},
                {"quartz", QUARTZ},
                {"purpur", {178, 76, 216}},
                {"dark_prismarine", {92, 219, 213}},
                {"prismarine", {76, 127, 153}},
                {"granite", DIRT},
                {"diorite", QUARTZ},
                {"andesite", STONE},
                {"tuff", {57, 41, 35}},
                {"calcite", {209, 177, 161}},
                {"cinnabar", RED},
                {"sulfur", YELLOW},
                {"mud_brick", {135, 107, 98}},
                {"resin_brick", {159, 82, 36}},
                {"packed_ice", {160, 160, 255}},

                {"deepslate", DEEPSLATE},
                {"_ore", STONE},
                {"stone", STONE},
                {"bedrock", STONE},
                {"furnace", STONE},
                {"ender_chest", STONE},
                {"brick_block", RED},
{"brick_stairs", RED},
{"brick_wall", RED},
{"brick_slab", RED},
{"brick_double_slab", RED},
                {"oxidized", {22, 126, 134}},
                {"weathered", {58, 142, 140}},
                {"exposed", {135, 107, 98}},
                {"copper", ORANGE},
                {"iron", {167, 167, 167}},
                {"gold", {250, 238, 77}},
                {"diamond", {92, 219, 213}},

                {"tinted_glass", {76, 76, 76}},  // світла не пропускає, тож і на мапі непрозоре

                // вовна й бетон; «light_» стоять вище, бо «gray_» підходить і їм
                {"light_gray_", {153, 153, 153}},
                {"light_blue_", {102, 153, 216}},
                {"white_", WHITE},
                {"gray_", {76, 76, 76}},
                {"black_", BLACK},
                {"brown_", BROWN},
                {"red_", RED},
                {"orange_", ORANGE},
                {"yellow_", YELLOW},
                {"lime_", {127, 204, 25}},
                {"green_", {102, 127, 51}},
                {"cyan_", {76, 127, 153}},
                {"blue_", BLUE},
                {"purple_", PURPLE},
                {"magenta_", {178, 76, 216}},
                {"pink_", {242, 127, 165}},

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
                {"fence_gate", WOOD},
                {"standing_sign", WOOD},
                {"chest", WOOD},
                {"crafting_table", WOOD},
                {"frame", WOOD},
                {"bookshelf", WOOD},
{"torch", YELLOW},
                {"minecraft:bed", WHITE},  // нижче за bedrock: його назва починається так само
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
