#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace gc::game {
    // Картинки мап. Самі картинки на диск не пишуться: мод дає їх щоразу, коли вмикається
    class Maps {
    public:
        static constexpr int SIZE = 128;  // мапа завжди 128×128 точок
        static constexpr std::size_t BYTES = SIZE * SIZE * 4;

        // рядок за рядком згори, на кожну точку чотири байти: червоний, зелений, синій, непрозорість
        using Pixels = std::vector<std::uint8_t>;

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

        // нова картинка або заміна старої; pixels має бути рівно BYTES
        void set(std::int64_t id, Pixels pixels) {
            pictures_.insert_or_assign(id, std::move(pixels));
            changed_.insert(id);
        }

        // nullptr, якщо такої картинки немає
        const Pixels* find(std::int64_t id) const {
            const auto it = pictures_.find(id);
            return it == pictures_.end() ? nullptr : &it->second;
        }

        // що змінилося з минулого виклику
        std::unordered_set<std::int64_t> takeChanges() {
            return std::exchange(changed_, {});
        }

    private:
        std::unordered_map<std::int64_t, Pixels> pictures_;
        std::unordered_set<std::int64_t> changed_;
    };
}  // namespace gc::game
