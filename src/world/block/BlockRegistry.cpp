#include "BlockRegistry.hpp"

#include <stdexcept>
#include <string>

namespace gc::world {
    void BlockRegistry::addState(entt::entity type, std::int32_t hash) {
        const auto* collision = types_.try_get<Collision>(type);
        const Block block{.type = type, .hash = hash, .solid = !collision || collision->solid};
        if (!states_.emplace(hash, block).second) {
            throw std::logic_error("блок уже є в реєстрі: " + std::string{types_.get<BlockType>(type).name});
        }
    }

    const Block* BlockRegistry::find(std::int32_t hash) const {
        const auto it = states_.find(hash);
        return it == states_.end() ? nullptr : &it->second;
    }

    bool BlockRegistry::isSolid(std::int32_t hash) const {
        const auto* block = find(hash);
        return !block || block->solid;
    }
}  // namespace gc::world
