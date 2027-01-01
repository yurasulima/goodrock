#pragma once

#include <goodrock/Mod.hpp>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "Vanilla.hpp"

namespace test_world {
    // Сітка на підлозі. Гравець стоїть у (0, 0): блоки в нього на півдні, моби на півночі,
    // тому перша назва щоразу ліворуч
    struct Grid {
        int startX;
        int startZ;
        int stepX;  // відстань між сусідами в ряду, зі знаком
        int stepZ;  // відстань між рядами, зі знаком
        int columns;

        goodrock::Position place(int index) const {
            return {startX + index % columns * stepX, 1, startZ + index / columns * stepZ};
        }

        // котрий за рахунком стоїть у цій точці; порожньо, якщо це прохід або сітка вже скінчилася
        std::optional<int> indexAt(int x, int z, int count) const {
            const int fromX = x - startX;
            const int fromZ = z - startZ;
            if (fromX % stepX != 0 || fromZ % stepZ != 0) {
                return std::nullopt;
            }
            const int column = fromX / stepX;
            const int row = fromZ / stepZ;
            const int index = row * columns + column;
            if (column < 0 || column >= columns || row < 0 || index >= count) {
                return std::nullopt;
            }
            return index;
        }
    };

    inline constexpr Grid BLOCK_GRID{.startX = 39, .startZ = 8, .stepX = -2, .stepZ = 3, .columns = 40};
    inline constexpr Grid ITEM_GRID{.startX = 25, .startZ = -10, .stepX = 2, .stepZ = -3, .columns = 40};
    inline constexpr Grid MOB_GRID{.startX = -22, .startZ = -10, .stepX = 5, .stepZ = -5, .columns = 10};

    // "waxed_copper_door" не влазить в один рядок таблички, тож переносимо після "_"
    inline std::string wrap(std::string_view name) {
        constexpr std::size_t WIDTH = 14;
        std::string text;
        std::size_t used = 0;
        while (!name.empty()) {
            const auto word =
                    name.substr(0, name.find('_') == std::string_view::npos ? name.size() : name.find('_') + 1);
            if (used > 0 && used + word.size() > WIDTH) {
                text += '\n';
                used = 0;
            }
            text += word;
            used += word.size();
            name.remove_prefix(word.size());
        }
        return text;
    }

    inline std::string idOf(std::string_view name) {
        return "minecraft:" + std::string{name};
    }

    // Плаский світ із пісковику. На ньому стоять усі ванільні блоки, по одному кожного виду,
    // а замість тих, яких ядро ще не знає, таблички з назвою. З мобами так само: таблички ставить генератор,
    // а самих мобів мод, бо генератор уміє лише блоки
    class TestGenerator final : public goodrock::Generator {
    public:
        explicit TestGenerator(const goodrock::Registry& registry)
            : air_{registry.block("minecraft:air")},
              sandstone_{registry.block("minecraft:sandstone")},
              water_{registry.block("minecraft:water")},
              frameBlock_{registry.block("minecraft:frame", {{"facing_direction", 1}})},
              blockSign_{registry.block("minecraft:standing_sign", {{"ground_sign_direction", 8}})},  // на північ
              mobSign_{registry.block("minecraft:standing_sign", {{"ground_sign_direction", 0}})} {  // на південь
            for (const auto name : BLOCKS) {
                blocks_.push_back(standFor(registry, name));
            }
            for (const auto name : VANILLA_ITEMS) {
                items_.push_back({.name = name, .isKnown = registry.hasItem(idOf(name))});
            }
            for (const auto name : VANILLA_MOBS) {
                Stand stand{.block = air_, .above = air_, .floor = sandstone_};
                if (!registry.hasMob(idOf(name))) {
                    stand.sign = wrap(name);
                }
                mobs_.push_back(stand);
            }
        }

        void generate(goodrock::Chunk& chunk, int chunkX, int chunkZ) const override {
            for (int x = 0; x < 16; ++x) {
                for (int z = 0; z < 16; ++z) {
                    chunk.fill(x, z, BOTTOM, FLOOR, sandstone_);
                    const int worldX = chunkX * 16 + x;
                    const int worldZ = chunkZ * 16 + z;
                    if (const auto* stand = find(BLOCK_GRID, blocks_, worldX, worldZ)) {
                        put(chunk, x, z, *stand, blockSign_);
                    } else if (const auto* item = find(ITEM_GRID, items_, worldX, worldZ)) {
                        putItem(chunk, x, z, *item, frameBlock_, mobSign_);
                    } else if (const auto* mob = find(MOB_GRID, mobs_, worldX, worldZ)) {
                        put(chunk, x, z, *mob, mobSign_);
                    } else if (const auto* before = find(BLOCK_GRID, blocks_, worldX, worldZ - 1);
                               before && before->needsWater) {
                        chunk.setBlock(x, FLOOR, z, water_);
                    }
                }
            }
        }

        int surfaceHeight(int, int) const override {
            return FLOOR;
        }
        goodrock::Position spawn() const override {
            return {0, FLOOR + 1, 0};
        }
        // Інакше табличка в чанку, де гравець щось змінив, лишилася б і тоді, коли блок уже додали
        bool keepsChanges() const override {
            return false;
        }

    private:
        static constexpr int FLOOR = 0;
        static constexpr int BOTTOM = -3;

        // що стоїть в одній клітинці сітки
        struct Stand {
            goodrock::BlockId block;
            goodrock::BlockId above;
            goodrock::BlockId floor;
            bool needsWater = false;  // вода в підлозі поруч
            std::string sign{};  // не порожньо: блока немає, замість нього табличка
        };

        struct ItemStand {
            std::string_view name;
            bool isKnown = false;
        };

        Stand standFor(const goodrock::Registry& registry, std::string_view name) const {
            const auto id = idOf(name);
            Stand stand{.block = air_, .above = air_, .floor = sandstone_};
            if (!registry.hasBlock(id)) {
                stand.sign = wrap(name);
                return stand;
            }
            const auto block = registry.block(id);
            if (name == "water" || name == "flowing_water") {
                stand.floor = block;  // у підлозі, щоб не розтеклася
            } else if (name == "farmland") {
                stand.floor = block;
                stand.needsWater = true;  // без води вона скоро стала б землею
            } else if (name == "wheat") {
                stand.block = block;
                stand.floor = registry.block("minecraft:farmland");
                stand.needsWater = true;
            } else if (name == "frame") {
                stand.block = registry.block(id, {{"facing_direction", 1}});  // лежить на підлозі
            } else {
                stand.block = block;
                if (name.ends_with("_door")) {
                    stand.above = registry.block(id, {{"upper_block_bit", true}});
                }
            }
            return stand;
        }

        template <typename T>
        static const T* find(const Grid& grid, const std::vector<T>& stands, int x, int z) {
            const auto index = grid.indexAt(x, z, static_cast<int>(stands.size()));
            return index ? &stands[static_cast<std::size_t>(*index)] : nullptr;
        }

        static void put(goodrock::Chunk& chunk, int x, int z, const Stand& stand, goodrock::BlockId sign) {
            chunk.setBlock(x, FLOOR, z, stand.floor);
            if (!stand.sign.empty()) {
                chunk.setSign(x, FLOOR + 1, z, sign, stand.sign);
                return;
            }
            chunk.setBlock(x, FLOOR + 1, z, stand.block);
            chunk.setBlock(x, FLOOR + 2, z, stand.above);
        }

        static void putItem(goodrock::Chunk& chunk, int x, int z, const ItemStand& item, goodrock::BlockId frameBlock, goodrock::BlockId signBlock) {
            chunk.setFrame(x, FLOOR + 1, z, frameBlock, idOf(item.name), signBlock, item.isKnown ? "" : wrap(item.name));
        }

        goodrock::BlockId air_;
        goodrock::BlockId sandstone_;
        goodrock::BlockId water_;
        goodrock::BlockId frameBlock_;
        goodrock::BlockId blockSign_;
        goodrock::BlockId mobSign_;
        std::vector<Stand> blocks_;
        std::vector<ItemStand> items_;
        std::vector<Stand> mobs_;
    };

    // ставить усіх мобів, яких знає ядро, на їхні місця в сітці
    inline void spawnMobs(goodrock::Server& server) {
        int index = 0;
        for (const auto name : VANILLA_MOBS) {
            server.spawnMob(idOf(name), MOB_GRID.place(index++), false);  // false: ядро його не знає, там табличка
        }
    }
}  // namespace test_world
