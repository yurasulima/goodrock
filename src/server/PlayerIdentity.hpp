#pragma once

#include <string>

#include "core/Types.hpp"

namespace gc::server {
    struct PlayerIdentity {
        std::string name;
        std::string xuid;  // номер акаунта Xbox, ніколи не змінюється
        core::Uuid uuid{};
    };
}  // namespace gc::server
