#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace gc::game {
    // Картинки мап. Ті, що вже є у світі, читаються з бази, коли вперше знадобляться
    class Maps {
    public:
        static constexpr int SIZE = 128;  // мапа завжди 128×128 точок
        static constexpr std::size_t BYTES = SIZE * SIZE * 4;

        // рядок за рядком згори, на кожну точку чотири байти: червоний, зелений, синій, непрозорість
        using Pixels = std::vector<std::uint8_t>;
        using Load = std::function<std::optional<Pixels>(std::int64_t id)>;

        // Номер мапи за назвою картинки (хеш FNV-1a). Він завжди той самий, тому предмет в інвентарі
        // впізнає свою картинку й після перезапуску
        static constexpr std::int64_t idOf(std::string_view name) {
            std::uint64_t hash = 0xcbf29ce484222325;
            for (const char c : name) {
                hash = (hash ^ static_cast<std::uint8_t>(c)) * 0x100000001b3;
            }
            // завжди додатний, з бітом 62: у мап місцевості його немає
            return static_cast<std::int64_t>((hash >> 2) | (std::uint64_t{1} << 62));
        }

        // звідки брати картинки, збережені раніше
        void setSource(Load load) {
            load_ = std::move(load);
        }

        // Мапа місцевості знає своє місце з номера: у ньому квадрат світу й випадкове число, щоб дві мапи
        // того самого місця були різні. Центр квадрата в блоках: x * SIZE, z * SIZE
        struct Region {
            int x, z;

            bool operator==(const Region&) const = default;
        };
        static constexpr std::int64_t terrainId(Region region, std::uint32_t random) {
            constexpr std::uint64_t MASK = (1 << 19) - 1;  // по 19 бітів на x і z: вистачає на весь світ
            return static_cast<std::int64_t>(std::uint64_t{1} << 61 | (static_cast<std::uint64_t>(region.x) & MASK) << 42 |
                                             (static_cast<std::uint64_t>(region.z) & MASK) << 23 | (random & 0x7fffff));
        }
        // nullopt, якщо це мапа з картинкою
        static constexpr std::optional<Region> regionOf(std::int64_t map) {
            if (map >> 61 != 1) {
                return std::nullopt;
            }
            // зсув ліворуч і назад повертає знак від'ємним числам
            return Region{static_cast<int>(map << 3 >> 45), static_cast<int>(map << 22 >> 45)};
        }

        // шматок мапи TILE×TILE точок: стільки займає один чанк
        static constexpr int TILE = 16;
        using Tile = std::array<std::uint8_t, TILE * TILE * 4>;
        struct TileChange {
            std::int64_t map;
            int x, y;  // номер шматка на мапі, 0..7
            Tile pixels;
        };

        // Нова картинка або заміна старої; pixels має бути рівно BYTES.
        // Моди дають ті самі картинки щоразу, коли вмикаються: тоді ні писати, ні показувати нічого
        void set(std::int64_t id, Pixels pixels) {
            if (const auto* old = find(id); old && *old == pixels) {
                return;
            }
            pictures_.insert_or_assign(id, std::move(pixels));
            changed_.insert(id);
            unsaved_.insert(id);
        }

        // малює шматок наявної мапи; якщо там уже те саме, нічого не робить
        void draw(std::int64_t id, int x, int y, const Tile& pixels) {
            if (!find(id)) {
                return;
            }
            auto& picture = pictures_.at(id);
            bool changed = false;
            for (int row = 0; row < TILE; ++row) {
                const auto from = pixels.begin() + row * TILE * 4;
                const auto to = picture.begin() + ((y * TILE + row) * SIZE + x * TILE) * 4;
                if (!std::equal(from, from + TILE * 4, to)) {
                    std::copy_n(from, TILE * 4, to);
                    changed = true;
                }
            }
            if (changed) {
                tiles_.push_back({id, x, y, pixels});
                unsaved_.insert(id);
            }
        }

        // nullptr, якщо такої картинки немає
        const Pixels* find(std::int64_t id) {
            if (const auto it = pictures_.find(id); it != pictures_.end()) {
                return &it->second;
            }
            auto saved = load_ ? load_(id) : std::nullopt;
            return saved ? &pictures_.emplace(id, std::move(*saved)).first->second : nullptr;
        }

        // що змінилося з минулого виклику: картинки цілком і окремі шматки
        std::unordered_set<std::int64_t> takeChanges() {
            return std::exchange(changed_, {});
        }
        std::vector<TileChange> takeTiles() {
            return std::exchange(tiles_, {});
        }
        // що треба записати у світ
        std::unordered_set<std::int64_t> takeUnsaved() {
            return std::exchange(unsaved_, {});
        }

    private:
        Load load_;
        std::unordered_map<std::int64_t, Pixels> pictures_;
        std::unordered_set<std::int64_t> changed_;
        std::vector<TileChange> tiles_;
        std::unordered_set<std::int64_t> unsaved_;
    };
}  // namespace gc::game
