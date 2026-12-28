#pragma once

#include <filesystem>

#include "game/Maps.hpp"

namespace gc::mod {
    // Читає PNG чи JPEG і вписує в мапу: пропорції зберігає, зайве місце лишає прозорим.
    // std::runtime_error, якщо файлу немає або це не картинка
    game::Maps::Pixels loadPicture(const std::filesystem::path& file);
}  // namespace gc::mod
