#include "BlockRegistry.hpp"

#include <stdexcept>
#include <string>
#include <vector>

namespace gc::world {
    void BlockRegistry::addStates(entt::entity type, std::string_view name, std::span<const BlockProperty> properties) {
        const auto* collision = types_.try_get<Collision>(type);
        const bool solid = !collision || collision->solid;

        int total = 1;
        for (const auto& property : properties) {
            total *= property.count;
        }
        std::vector<BlockState> states(properties.size());
        for (int index = 0; index < total; ++index) {
            // номер стану розкладаємо на значення властивостей, як число на цифри
            int rest = index;
            for (std::size_t i = 0; i < properties.size(); ++i) {
                states[i] = properties[i].state(rest % properties[i].count);
                rest /= properties[i].count;
            }
            const auto hash = blockHash(name, states);
            if (!states_.emplace(hash, Block{.type = type, .hash = hash, .solid = solid}).second) {
                throw std::logic_error("блок уже є в реєстрі: " + std::string{name});
            }
            firstStates_.try_emplace(name, hash);
        }
    }

    const Block* BlockRegistry::find(std::int32_t hash) const {
        const auto it = states_.find(hash);
        return it == states_.end() ? nullptr : &it->second;
    }

    const Block* BlockRegistry::find(std::string_view name) const {
        const auto it = firstStates_.find(name);
        return it == firstStates_.end() ? nullptr : find(it->second);
    }

    bool BlockRegistry::isSolid(std::int32_t hash) const {
        const auto* block = find(hash);
        return !block || block->solid;
    }
}  // namespace gc::world
