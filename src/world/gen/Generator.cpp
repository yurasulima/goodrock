#include "Generator.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>

#include "world/TerrainGenerator.hpp"

namespace gc::world {
    namespace {
        using Shared = std::shared_ptr<const Generator>;

        struct Entry {
            std::string_view name;
            Shared (*make)(std::uint32_t seed);
        };

        constexpr Entry GENERATORS[]{
                {"hills", [](std::uint32_t seed) -> Shared { return std::make_shared<HillsGenerator>(seed); }},
        };
    }  // namespace

    std::shared_ptr<const Generator> makeGenerator(std::string_view name, std::uint32_t seed) {
        const auto* found = std::ranges::find(GENERATORS, name, &Entry::name);
        if (found == std::end(GENERATORS)) {
            std::string message = "немає генератора " + std::string{name} + ", є:";
            for (const auto known : generatorNames()) {
                message += " " + std::string{known};
            }
            throw std::invalid_argument(message);
        }
        return found->make(seed);
    }

    std::vector<std::string_view> generatorNames() {
        std::vector<std::string_view> names;
        for (const auto& entry : GENERATORS) {
            names.push_back(entry.name);
        }
        return names;
    }
}  // namespace gc::world
