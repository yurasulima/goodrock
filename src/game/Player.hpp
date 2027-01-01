#pragma once

#include <cstdint>
#include <optional>

#include "Digging.hpp"
#include "FallDamage.hpp"
#include "GameMode.hpp"
#include "Hunger.hpp"
#include "Inventory.hpp"
#include "PlayerData.hpp"
#include "world/item/Items.hpp"

namespace gc::game {
    // куди дивиться гравець, у градусах
    struct Look {
        float pitch = 0, yaw = 0, headYaw = 0;
    };

    // Гравець у грі: здоров'я, голод, режим, речі. Про мережу нічого не знає:
    // Session сама помічає, що змінилося, і показує клієнту
    class Player {
    public:
        Player() = default;
        explicit Player(const PlayerData& data);
        PlayerData data() const;  // що зберегти; місце дописує Session. Мертвого зберігаємо вже відродженим

        GameMode mode() const {
            return mode_;
        }
        void setMode(GameMode mode) {
            mode_ = mode;
        }
        bool isCreative() const {
            return mode_ == GameMode::CREATIVE;
        }

        // рух
        const Look& look() const {
            return look_;
        }
        void setLook(const Look& look) {
            look_ = look;
        }
        bool isSneaking() const {
            return sneaking_;
        }
        void setSneaking(bool sneaking) {
            sneaking_ = sneaking;
        }
        bool isSprinting() const {
            return sprinting_;
        }
        void setSprinting(bool sprinting) {
            sprinting_ = sprinting;
        }
        FallTracker& fall() {
            return fall_;
        }
        std::optional<Digging>& digging() {
            return digging_;
        }

        // здоров'я й голод
        int health() const {
            return health_;
        }
        bool isDead() const {
            return health_ == 0;
        }
        const Hunger& hunger() const {
            return hunger_;
        }
        void hurt(int damage);
        void heal(int amount);
        void tire(float points);  // рух і праця: у виживанні від них голоднішають
        void revive();            // повне здоров'я й ситість, падіння забуто

        // речі
        Inventory& inventory() {
            return inventory_;
        }
        const Inventory& inventory() const {
            return inventory_;
        }
        const ItemStack& held() const {
            return inventory_.at(heldSlot_);
        }
        int heldSlot() const {
            return heldSlot_;
        }
        // особисті предмети: ті самі в кожній ендер-скрині, після смерті лишаються
        EnderSlots& enderChest() {
            return enderChest_;
        }
        const EnderSlots& enderChest() const {
            return enderChest_;
        }
        // інструмент у руці; nullptr: рука або не інструмент
        const world::Tool* heldTool() const {
            return world::items().toolOf(held().id);
        }

        // узголів'я ліжка, біля якого він відродиться; порожньо: на спавні
        const std::optional<core::BlockPos>& spawnpoint() const {
            return spawnpoint_;
        }
        void setSpawnpoint(std::optional<core::BlockPos> spawnpoint) {
            spawnpoint_ = spawnpoint;
        }
        void hold(int slot);     // вибрав швидкий слот, 0..8
        void replaceOne(int slot, std::int16_t id);  // набрав чи вилив відро; у творчості предмет не міняється
        void consume(int slot);  // поставив блок чи з'їв: у виживанні предмет витрачається
        bool wearHeld();         // попрацював інструментом; false у творчості: там він не зношується

        // Клієнт просить з'їсти те, що в руці: і коли починає, і коли доїв. now це тік.
        // true, якщо саме зараз з'їв
        bool eatHeld(std::uint64_t now);
        void stopEating() {
            eatingSince_.reset();
        }

    private:
        EnderSlots enderChest_{};
        GameMode mode_ = GameMode::CREATIVE;
        Look look_;
        bool sneaking_ = false;
        bool sprinting_ = false;
        FallTracker fall_;
        std::optional<Digging> digging_;
        int health_ = MAX_HEALTH;
        Hunger hunger_;
        Inventory inventory_;
        int heldSlot_ = 0;
        std::optional<core::BlockPos> spawnpoint_;
        std::optional<std::uint64_t> eatingSince_;  // тік, коли почав їсти
    };
}  // namespace gc::game
