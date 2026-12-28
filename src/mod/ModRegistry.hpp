#pragma once

#include <vector>

#include "LoadedMod.hpp"
#include "world/gen/Generator.hpp"

namespace gc::mod {
    // Дає кожному моду додати своє до гри, поки світу ще немає.
    // Повертає моди, у яких це вийшло; про решту пише в лог
    std::vector<LoadedMod> registerMods(std::vector<LoadedMod> mods, world::Generators& generators);
}  // namespace gc::mod
