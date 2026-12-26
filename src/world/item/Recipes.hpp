#pragma once

#include <cstdint>
#include <initializer_list>
#include <string_view>
#include <vector>
#include <cstddef>
#include <unordered_map>
namespace gc::world {
    // група предметів, які підходять однаково: "minecraft:planks"
    struct Tag {
        std::string_view name;
    };

    // складник: предмет, група або порожня клітинка
    struct Ingredient {
        std::string_view name;  // порожнє: клітинка пуста
        bool isTag = false;

        Ingredient() = default;
        Ingredient(const char* item) : name{item} {}
        Ingredient(Tag tag) : name{tag.name}, isTag{true} {}

        bool empty() const {
            return name.empty();
        }
        bool accepts(std::int16_t item) const;  // чи підходить цей предмет
    };

    struct Result {
        std::string_view item;
        int count = 1;
    };

    // що означає буква на малюнку рецепта
    struct Key {
        char symbol;
        Ingredient ingredient;
    };
    // де це роблять
    enum class Station : std::uint8_t { CRAFTING_TABLE, FURNACE };
    struct Recipe {
        std::int16_t output;  // номер предмета, який вийде
        int count;
        int width = 0;  // 0: без форми
        int height = 0;
        std::vector<Ingredient> input;  // з формою: рядок за рядком
        Station station = Station::CRAFTING_TABLE;
    };

    // Помилка в рецепті (немає предмета, групи чи букви) дає std::logic_error
    class RecipeBook {
    public:
        void shapeless(Result result, std::initializer_list<Ingredient> input);

        // пробіл на малюнку: порожня клітинка
        void shaped(Result result, std::initializer_list<std::string_view> rows, std::initializer_list<Key> keys);

        void smelt(Result result, Ingredient input);
        // номер рецепта: його місце в книзі, з одиниці; nullptr, якщо такого немає
        const Recipe* find(std::uint64_t number) const;

        const Recipe* smelting(std::int16_t item) const;
        const std::vector<Recipe>& all() const {
            return recipes_;
        }

    private:
        void add(Result result, Recipe recipe);
        std::unordered_map<std::int16_t, std::size_t> smelting_;  // предмет -> місце в recipes_
        std::vector<Recipe> recipes_;
    };

    // одна на всю програму, як і items()
    const RecipeBook& recipes();
}  // namespace gc::world