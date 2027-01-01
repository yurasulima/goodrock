#include "BlockRegistry.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace gc::world {
    void BlockRegistry::addStates(entt::entity type, std::string_view name, std::span<const BlockProperty> properties) {
        const auto* collision = types_.try_get<Collision>(type);
        const bool solid = !collision || collision->solid;

        const bool opens = types_.all_of<Opens>(type);
        const bool opaque = solid && !types_.any_of<Transparent, Leaves, Stairs, Slab, Fence, Wall, FenceGate, Pane,
                                                    Door, Trapdoor, Pairs>(type);
        const auto* glows = types_.try_get<Glows>(type);

        int total = 1;
        for (const auto& property : properties) {
            total *= property.count;
        }
        std::vector<BlockState> states(properties.size());
        std::vector<std::int32_t> hashes;
        for (int index = 0; index < total; ++index) {
            // номер стану розкладаємо на значення властивостей, як число на цифри
            int rest = index;
            for (std::size_t i = 0; i < properties.size(); ++i) {
                states[i] = properties[i].state(rest % properties[i].count);
                rest /= properties[i].count;
            }
            const auto hash = blockHash(name, states);
            const bool open = opens && std::ranges::any_of(states, [](const BlockState& state) {
                                  return state.key == "open_bit" && state.value == decltype(state.value){true};
                              });
            if (!states_.emplace(hash, Block{.type = type,
                                           .hash = hash,
                                           .index = index,
                                           .solid = solid && !open,
                                           .opaque = opaque,
                                           .glow = glows ? glows->level : 0})
                         .second) {
                throw std::logic_error("блок уже є в реєстрі: " + std::string{name});
            }
            firstStates_.try_emplace(name, hash);
            hashes.push_back(hash);
        }
        types_.emplace<States>(type, std::vector(properties.begin(), properties.end()), std::move(hashes));
    }

    const Block* BlockRegistry::find(std::int32_t hash) const {
        const auto it = states_.find(hash);
        return it == states_.end() ? nullptr : &it->second;
    }

    const Block* BlockRegistry::find(std::string_view name) const {
        const auto it = firstStates_.find(name);
        return it == firstStates_.end() ? nullptr : find(it->second);
    }

    std::int32_t BlockRegistry::with(const Block& block, std::initializer_list<BlockState> changes) const {
        const auto& [properties, hashes] = types_.get<States>(block.type);
        int index = block.index;
        for (const auto& change : changes) {
            int step = 1;  // на скільки зсувається номер стану, коли значення властивості росте на одиницю
            for (const auto& property : properties) {
                if (property.key == change.key) {
                    const int current = index / step % property.count;
                    for (int value = 0; value < property.count; ++value) {
                        if (property.state(value).value == change.value) {
                            index += (value - current) * step;
                            break;
                        }
                    }
                    break;
                }
                step *= property.count;
            }
        }
        return hashes[static_cast<std::size_t>(index)];
    }

    std::int32_t BlockRegistry::sameState(const Block& block, const Block& other) const {
        return types_.get<States>(other.type).hashes.at(static_cast<std::size_t>(block.index));
    }

    bool BlockRegistry::isOn(const Block& block, std::string_view flag) const {
        // якщо вимкнути й нічого не змінилося, прапорець і так був вимкнений
        return with(block, {{flag, false}}) != block.hash;
    }
    int BlockRegistry::valueOf(const Block& block, std::string_view key) const {
        int rest = block.index;
        for (const auto& property : types_.get<States>(block.type).properties) {
            if (property.key == key) {
                return rest % property.count;
            }
            rest /= property.count;
        }
        return 0;
    }
    std::string BlockRegistry::propertyValue(const Block& block, std::string_view key) const {
        int rest = block.index;
        for (const auto& property : types_.get<States>(block.type).properties) {
            if (property.key == key) {
                const int index = rest % property.count;
                const auto state = property.state(index);
                if (const auto* str = std::get_if<std::string_view>(&state.value)) {
                    return std::string{*str};
                }
                if (const auto* b = std::get_if<bool>(&state.value)) {
                    return *b ? "true" : "false";
                }
                if (const auto* i = std::get_if<int>(&state.value)) {
                    return std::to_string(*i);
                }
            }
            rest /= property.count;
        }
        return "";
    }
    bool BlockRegistry::isSolid(std::int32_t hash) const {
        const auto* block = find(hash);
        return !block || block->solid;
    }
}  // namespace gc::world
