#include "Recipes.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

#include "Items.hpp"

namespace gc::world {
    namespace {
        constexpr Tag PLANKS{"minecraft:planks"};
        constexpr Tag STONES{"minecraft:stone_tool_materials"};
        constexpr Tag LOGS{"minecraft:logs_that_burn"};
        [[noreturn]] void fail(Result result, std::string_view why) {
            throw std::logic_error("рецепт " + std::string{result.item} + ": " + std::string{why});
        }
        // сходинки й блок, з якого їх роблять
        struct StairsOf {
            const char* stairs;
            const char* block;
        };
        constexpr StairsOf STAIRS[]{
            {"minecraft:oak_stairs", "minecraft:oak_planks"},
            {"minecraft:spruce_stairs", "minecraft:spruce_planks"},
            {"minecraft:birch_stairs", "minecraft:birch_planks"},
            {"minecraft:jungle_stairs", "minecraft:jungle_planks"},
            {"minecraft:acacia_stairs", "minecraft:acacia_planks"},
            {"minecraft:dark_oak_stairs", "minecraft:dark_oak_planks"},
            {"minecraft:stone_stairs", "minecraft:cobblestone"},
            {"minecraft:normal_stone_stairs", "minecraft:stone"},
            {"minecraft:mossy_cobblestone_stairs", "minecraft:mossy_cobblestone"},
            {"minecraft:stone_brick_stairs", "minecraft:stone_bricks"},
            {"minecraft:brick_stairs", "minecraft:brick_block"},
            {"minecraft:sandstone_stairs", "minecraft:sandstone"},
            {"minecraft:cobbled_deepslate_stairs", "minecraft:cobbled_deepslate"},
    };


        RecipeBook vanillaRecipes() {
            RecipeBook book;

            book.shapeless({"minecraft:oak_planks", 4}, {"minecraft:oak_log"});
            book.shapeless({"minecraft:birch_planks", 4}, {"minecraft:birch_log"});
            book.shapeless({"minecraft:spruce_planks", 4}, {"minecraft:spruce_log"});
            book.shapeless({"minecraft:jungle_planks", 4}, {"minecraft:jungle_log"});
            book.shapeless({"minecraft:acacia_planks", 4}, {"minecraft:acacia_log"});
            book.shapeless({"minecraft:dark_oak_planks", 4}, {"minecraft:dark_oak_log"});
            for (const auto& [stairs, block] : STAIRS) {
                book.shaped({stairs, 4},
                            {
                                "B  ",
                                "BB ",
                                "BBB"
                            },
                            {{'B', block}});
            }

            book.shaped({"minecraft:stick", 4},
                        {
                            "P",
                            "P"
                        },
                        {{'P', PLANKS}});

            book.shaped({"minecraft:crafting_table"},
                        {
                            "PP",
                            "PP"
                        },
                        {{'P', PLANKS}});

            book.shaped({"minecraft:empty_map"},
                        {
                            "PPP",
                            "PPP",
                            "PPP"
                        },
                        {{'P', "minecraft:paper"}});

            book.shaped({"minecraft:frame"},
                        {
                            "|||",
                            "|L|",
                            "|||"
                        },
                        {{'|', "minecraft:stick"}, {'L', "minecraft:leather"}});

            book.shaped({"minecraft:stone_bricks", 4},
                        {
                            "SS",
                            "SS"
                        },
                        {{'S', "minecraft:stone"}});

            book.shaped({"minecraft:wooden_door", 3},
                        {
                            "PP",
                            "PP",
                            "PP"
                        },
                        {{'P', "minecraft:oak_planks"}});

            book.shaped({"minecraft:trapdoor", 2},
                        {
                            "PPP",
                            "PPP"
                        },
                        {{'P', "minecraft:oak_planks"}});

            book.shaped({"minecraft:wooden_pickaxe"},
                        {
                            "PPP",
                            " | ",
                            " | "
                        },
                        {{'P', PLANKS}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:wooden_axe"},
                        {
                            "PP",
                            "P|",
                            " |"
                        },
                        {{'P', PLANKS}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:wooden_shovel"},
                        {
                            "P",
                            "|",
                            "|"
                        },
                        {{'P', PLANKS}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:wooden_hoe"},
                        {
                            "PP",
                            " |",
                            " |"
                        },
                        {{'P', PLANKS}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:stone_pickaxe"},
                        {
                            "SSS",
                            " | ",
                            " | "
                        },
                        {{'S', STONES}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:stone_axe"},
                        {
                            "SS",
                            "S|",
                            " |"
                        },
                        {{'S', STONES}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:stone_shovel"},
                        {
                            "S",
                            "|",
                            "|"
                        },
                        {{'S', STONES}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:stone_hoe"},
                        {
                            "SS",
                            " |",
                            " |"
                        },
                        {{'S', STONES}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:chest"},
                        {
                            "PPP",
                            "P P",
                            "PPP"
                        },
                        {{'P', PLANKS}});


            book.shaped({"minecraft:furnace"},
            {
                "SSS",
                "S S",
                "SSS"
            },
            {{'S', STONES}});

            book.shaped({"minecraft:brick_block"},
                        {
                            "BB",
                            "BB"
                        },
                        {{'B', "minecraft:brick"}});




            book.shaped({"minecraft:iron_pickaxe"},
            {
                "III",
                " | ",
                " | "
            },
            {{'I', "minecraft:iron_ingot"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:iron_axe"},
                        {
                            "II",
                            "I|",
                            " |"
                        },
                        {{'I', "minecraft:iron_ingot"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:iron_shovel"},
                        {
                            "I",
                            "|",
                            "|"
                        },
                        {{'I', "minecraft:iron_ingot"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:iron_sword"},
                        {
                            "I",
                            "I",
                            "|"
                        },
                        {{'I', "minecraft:iron_ingot"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:iron_block"},
                        {
                            "III",
                            "III",
                            "III"
                        },
                        {{'I', "minecraft:iron_ingot"}});


            book.shaped({"minecraft:iron_hoe"},
            {
                "II",
                " |",
                " |"
            },
            {{'I', "minecraft:iron_ingot"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:golden_pickaxe"},
                        {
                            "GGG",
                            " | ",
                            " | "
                        },
                        {{'G', "minecraft:gold_ingot"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:golden_axe"},
                        {
                            "GG",
                            "G|",
                            " |"
                        },
                        {{'G', "minecraft:gold_ingot"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:golden_shovel"},
                        {
                            "G",
                            "|",
                            "|"
                        },
                        {{'G', "minecraft:gold_ingot"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:golden_hoe"},
                        {
                            "GG",
                            " |",
                            " |"
                        },
                        {{'G', "minecraft:gold_ingot"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:diamond_pickaxe"},
                        {
                            "DDD",
                            " | ",
                            " | "
                        },
                        {{'D', "minecraft:diamond"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:diamond_axe"},
                        {
                            "DD",
                            "D|",
                            " |"
                        },
                        {{'D', "minecraft:diamond"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:diamond_shovel"},
                        {
                            "D",
                            "|",
                            "|"
                        },
                        {{'D', "minecraft:diamond"}, {'|', "minecraft:stick"}});

            book.shaped({"minecraft:diamond_hoe"},
                        {
                            "DD",
                            " |",
                            " |"
                        },
                        {{'D', "minecraft:diamond"}, {'|', "minecraft:stick"}});
            book.shaped({"minecraft:bucket"},
                        {
                            "I I",
                            " I "
                        },
                        {{'I', "minecraft:iron_ingot"}});
            book.shaped({"minecraft:bread"}, {"WWW"}, {{'W', "minecraft:wheat"}});
            book.shapeless({"minecraft:iron_ingot", 9}, {"minecraft:iron_block"});
            book.smelt({"minecraft:stone"}, "minecraft:cobblestone");
            book.smelt({"minecraft:smooth_stone"}, "minecraft:stone");
            book.smelt({"minecraft:glass"}, "minecraft:sand");
            book.smelt({"minecraft:brick"}, "minecraft:clay_ball");
            book.smelt({"minecraft:netherbrick"}, "minecraft:netherrack");
            book.smelt({"minecraft:iron_ingot"}, "minecraft:raw_iron");
            book.smelt({"minecraft:gold_ingot"}, "minecraft:raw_gold");
            book.smelt({"minecraft:charcoal"}, LOGS);

            book.shaped({"minecraft:ender_chest"},
            {
                "OOO",
                "OEO",
                "OOO"
            },
            {{'O', "minecraft:obsidian"}, {'E', "minecraft:ender_eye"}});
            return book;
        }
    } // namespace

    bool Ingredient::accepts(std::int16_t item) const {
        if (isTag) {
            return std::ranges::contains(items().tagged(name), item);
        }
        const auto *wanted = items().find(name);
        return wanted && wanted->id == item;
    }

    void RecipeBook::shapeless(Result result, std::initializer_list<Ingredient> input) {
        add(result, {.input = input});
    }

    void RecipeBook::shaped(Result result, std::initializer_list<std::string_view> rows,
                            std::initializer_list<Key> keys) {
        if (rows.size() == 0) {
            fail(result, "порожній малюнок");
        }
        const auto width = rows.begin()->size();
        std::vector<Ingredient> input;
        for (const auto row: rows) {
            if (row.size() != width) {
                fail(result, "рядки різної довжини");
            }
            for (const char symbol: row) {
                if (symbol == ' ') {
                    input.emplace_back();
                    continue;
                }
                const auto key = std::ranges::find(keys, symbol, &Key::symbol);
                if (key == keys.end()) {
                    fail(result, std::string{"невідома буква "} + symbol);
                }
                input.push_back(key->ingredient);
            }
        }
        add(result, {
                .width = static_cast<int>(width), .height = static_cast<int>(rows.size()), .input = std::move(input)
            });
    }
    void RecipeBook::smelt(Result result, Ingredient input) {
        add(result, {.input = {input}, .station = Station::FURNACE});
        const auto remember = [&](std::int16_t item) {
            if (!smelting_.emplace(item, recipes_.size() - 1).second) {
                fail(result, "цей предмет уже плавиться в щось інше");
            }
        };
        if (!input.isTag) {
            remember(items().find(input.name)->id);
            return;
        }
        for (const auto item : items().tagged(input.name)) {
            remember(item);
        }
    }

    const Recipe* RecipeBook::smelting(std::int16_t item) const {
        const auto it = smelting_.find(item);
        return it == smelting_.end() ? nullptr : &recipes_[it->second];
    }
    const Recipe *RecipeBook::find(std::uint64_t number) const {
        return number == 0 || number > recipes_.size() ? nullptr : &recipes_[number - 1];
    }

    void RecipeBook::add(Result result, Recipe recipe) {
        const auto *output = items().find(result.item);
        if (!output) {
            fail(result, "такого предмета немає");
        }
        for (const auto &ingredient: recipe.input) {
            const bool known = ingredient.isTag
                                   ? !items().tagged(ingredient.name).empty()
                                   : ingredient.empty() || items().find(ingredient.name);
            if (!known) {
                fail(result, "немає складника " + std::string{ingredient.name});
            }
        }
        recipe.output = output->id;
        recipe.count = result.count;
        recipes_.push_back(std::move(recipe));
    }

    const RecipeBook &recipes() {
        static const auto book = vanillaRecipes();
        return book;
    }
} // namespace gc::world
