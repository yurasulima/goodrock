#pragma once

#include <entt/entity/registry.hpp>

#include "Session.hpp"

namespace gc::server {
    // spawn == true: гравець ще не бачив мобів
    void replicate(const entt::registry& registry, Session& session, bool spawn);
}