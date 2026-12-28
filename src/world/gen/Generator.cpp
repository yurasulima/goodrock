#include "Generator.hpp"

#include <stdexcept>
#include <utility>

#include "world/gen/HillsGenerator.hpp"

namespace gc::world {
    Generators::Generators() {
        add("hills", [](std::uint32_t seed) { return std::make_shared<HillsGenerator>(seed); });
    }

    void Generators::add(const std::string& name, GeneratorFactory make) {
        if (!factories_.emplace(name, std::move(make)).second) {
            throw std::invalid_argument("генератор " + name + " вже є");
        }
    }

    std::shared_ptr<const Generator> Generators::make(const std::string& name, std::uint32_t seed) const {
        const auto found = factories_.find(name);
        if (found == factories_.end()) {
            std::string message = "немає генератора " + name + ", є:";
            for (const auto& [known, factory] : factories_) {
                message += " " + known;
            }
            throw std::invalid_argument(message);
        }
        return found->second(seed);
    }

    std::shared_ptr<const Generator> makeGenerator(const std::string& name, std::uint32_t seed) {
        return Generators{}.make(name, seed);
    }
}  // namespace gc::world
