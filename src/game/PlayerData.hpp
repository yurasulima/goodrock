#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <vector>
#include "Hunger.hpp"
#include "GameMode.hpp"
#include "Inventory.hpp"
#include "core/Types.hpp"
#include <array>
namespace gc::game {
    inline constexpr core::Vec3 SPAWN{8.f, 18.f, 8.f};
    inline constexpr int MAX_HEALTH = 20;  // десять сердець, 1 це пів серця

    using EnderSlots = std::array<ItemStack, 27>;  // особиста скриня, одна на всі ендер-скрині світу
    struct PlayerData {
        core::Vec3 position = SPAWN;  // ноги
        float pitch = 0;
        float yaw = 0;
        Inventory inventory;
        GameMode mode = GameMode::CREATIVE;
        int health = MAX_HEALTH;
        Hunger hunger;
        EnderSlots enderChest{};
        std::optional<core::BlockPos> spawnpoint;  // ліжко, біля якого відродитися
    };

    PlayerData newPlayer();
    std::string playerKey(const std::string& xuid);
    std::vector<std::uint8_t> packPlayer(const PlayerData& player);
    // std::exception, якщо дані зіпсовані
    PlayerData unpackPlayer(std::span<const std::uint8_t> data);
}  // namespace gc::game
