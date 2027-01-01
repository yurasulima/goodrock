#include "Player.hpp"

#include <algorithm>

namespace gc::game {
    Player::Player(const PlayerData &data)
        : mode_{data.mode},
          look_{.pitch = data.pitch, .yaw = data.yaw, .headYaw = data.yaw},
          health_{data.health},
          hunger_{data.hunger},
          inventory_{data.inventory},
          enderChest_{data.enderChest},
          spawnpoint_{data.spawnpoint} {
    }

    PlayerData Player::data() const {
        return {
            .pitch = look_.pitch,
            .yaw = look_.yaw,
            .inventory = inventory_,
            .mode = mode_,
            .health = isDead() ? MAX_HEALTH : health_,
            .hunger = isDead() ? Hunger{} : hunger_,
            .enderChest = enderChest_,
            .spawnpoint = spawnpoint_
        };
    }

    void Player::hurt(int damage) {
        health_ = std::max(health_ - damage, 0);
    }

    void Player::heal(int amount) {
        health_ = std::min(health_ + amount, MAX_HEALTH);
    }

    void Player::tire(float points) {
        if (!isCreative()) {
            hunger_.tire(points);
        }
    }

    void Player::revive() {
        health_ = MAX_HEALTH;
        hunger_ = {};
        fall_ = {};
        stopEating();
    }

    void Player::hold(int slot) {
        if (heldSlot_ != slot) {
            stopEating(); // узяв інше, не доївши
        }
        heldSlot_ = slot;
    }

    void Player::replaceOne(int slot, std::int16_t id) {
        if (!isCreative()) {
            inventory_.replaceOne(slot, id);
        }
    }

    void Player::consume(int slot) {
        if (!isCreative()) {
            inventory_.remove(slot, 1);
        }
    }

    bool Player::wearHeld() {
        if (isCreative()) {
            return false;
        }
        inventory_.wear(heldSlot_);
        return true;
    }

    bool Player::eatHeld(std::uint64_t now) {
        constexpr std::uint64_t EATING = 32; // стільки тіків їдять
        constexpr std::uint64_t EARLY = 4; // пакети приходять нерівно
        constexpr std::uint64_t LATE = 20;

        const auto *food = world::items().foodOf(held().id);
        if (!food || isCreative() || hunger_.isFull()) {
            stopEating();
            return false;
        }
        const auto chewed = eatingSince_ ? now - *eatingSince_ : 0;
        if (eatingSince_ && chewed < EATING - EARLY) {
            return false; // ще жує
        }
        const bool eaten = eatingSince_ && chewed <= EATING + LATE;
        if (eaten) {
            consume(heldSlot_);
            hunger_.eat(*food);
        }
        eatingSince_ = now; // тримає кнопку далі: їсть наступний
        return eaten;
    }
} // namespace gc::game
