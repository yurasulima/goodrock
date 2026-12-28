#pragma once

#include <filesystem>
#include <goodrock/Mod.hpp>
#include <memory>
#include <string>
#include <vector>

namespace gc::mod {
    // Порядок полів важливий: мод знищується раніше за бібліотеку, у якій лежить його код
    struct LoadedMod {
        std::string name;
        std::shared_ptr<void> library;
        std::unique_ptr<goodrock::Mod, void (*)(goodrock::Mod*)> mod;
    };

    // Завантажує всі моди з папки. Зіпсований мод пропускає й пише про це в лог
    std::vector<LoadedMod> loadMods(const std::filesystem::path& folder);
}  // namespace gc::mod