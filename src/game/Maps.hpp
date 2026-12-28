#pragma once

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
            // завжди додатний і великий: малі номери лишаємо для мап місцевості
            return static_cast<std::int64_t>((hash >> 2) | (std::uint64_t{1} << 62));
        }

        // звідки брати картинки, збережені раніше
        void setSource(Load load) {
            load_ = std::move(load);
        }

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

        // nullptr, якщо такої картинки немає
        const Pixels* find(std::int64_t id) {
            if (const auto it = pictures_.find(id); it != pictures_.end()) {
                return &it->second;
            }
            auto saved = load_ ? load_(id) : std::nullopt;
            return saved ? &pictures_.emplace(id, std::move(*saved)).first->second : nullptr;
        }

        // що змінилося з минулого виклику
        std::unordered_set<std::int64_t> takeChanges() {
            return std::exchange(changed_, {});
        }
        // що треба записати у світ
        std::unordered_set<std::int64_t> takeUnsaved() {
            return std::exchange(unsaved_, {});
        }

    private:
        Load load_;
        std::unordered_map<std::int64_t, Pixels> pictures_;
        std::unordered_set<std::int64_t> changed_;
        std::unordered_set<std::int64_t> unsaved_;
    };
}  // namespace gc::game
