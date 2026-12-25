#pragma once
 
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "GameMode.hpp"
#include "Inventory.hpp"
#include "core/Types.hpp"
 
namespace gc::game {
    // усе, що пам'ятаємо про гравця між заходами
    struct PlayerData {
        core::Vec3 position{8.f, 18.f, 8.f};  // ноги; спочатку точка спавну
        float pitch = 0;
        float yaw = 0;
        Inventory inventory;
        GameMode mode = GameMode::CREATIVE;
    };
 
    PlayerData newPlayer();  // хто зайшов уперше
    std::string playerKey(const std::string& xuid);
    std::vector<std::uint8_t> packPlayer(const PlayerData& player);
    // std::exception, якщо дані зіпсовані
    PlayerData unpackPlayer(std::span<const std::uint8_t> data);
}  // namespace gc::game
 