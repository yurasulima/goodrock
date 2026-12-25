#include "PlayerData.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

#include "core/BinaryStream.hpp"
#include "world/item/Items.hpp"

namespace gc::game {
    namespace {
        constexpr std::uint8_t VERSION = 4;  // збільшити, якщо зміниться формат

        // що лежить у швидких слотах новачка
        constexpr std::array<std::int16_t, Inventory::HOTBAR> STARTER{
                world::itemId("minecraft:stone"),      world::itemId("minecraft:cobblestone"),
                world::itemId("minecraft:dirt"),       world::itemId("minecraft:grass_block"),
                world::itemId("minecraft:sand"),       world::itemId("minecraft:oak_log"),
                world::itemId("minecraft:oak_planks"), world::itemId("minecraft:glass"),
                world::itemId("minecraft:bedrock"),
        };

        bool isGood(const core::Vec3& p) {
            constexpr float LIMIT = 30'000'000.f;
            // нижче світу опиняється той, хто провалився: повернемо його на спавн
            return std::abs(p.x) <= LIMIT && std::abs(p.z) <= LIMIT && p.y >= -64.f && p.y <= 1000.f;
        }
    }  // namespace

    PlayerData newPlayer() {
        PlayerData player;
        for (int slot = 0; slot < Inventory::HOTBAR; ++slot) {
            player.inventory.put(slot, STARTER.at(slot), 1);
        }
        return player;
    }

    std::string playerKey(const std::string& xuid) {
        return "player:" + xuid;
    }

    std::vector<std::uint8_t> packPlayer(const PlayerData& player) {
        auto inventory = player.inventory;  // копія: справжній курсор не чіпаємо
        inventory.returnItems();            // щоб предмети з курсора й сітки крафту теж збереглися

        core::BinaryWriter w;
        w.u8(VERSION);
        w.vec3(player.position);
        w.f32(player.pitch);
        w.f32(player.yaw);
        for (int slot = 0; slot < Inventory::SLOTS; ++slot) {
            const auto& stack = inventory.at(slot);
            w.varint(stack.id);
            w.u8(stack.count);
            w.varuint(stack.damage);  // з'явилося у версії 4
        }
        w.u8(static_cast<std::uint8_t>(player.mode));    // з'явилося у версії 2
        w.u8(static_cast<std::uint8_t>(player.health));  // у версії 3
        return w.data();
    }

    PlayerData unpackPlayer(std::span<const std::uint8_t> data) {
        core::BinaryReader r{data};
        const int version = r.u8();
        if (version < 1 || version > VERSION) {
            throw std::runtime_error("невідома версія даних гравця");
        }
        PlayerData player;
        if (const auto position = r.vec3(); isGood(position)) {
            player.position = position;
        }
        player.pitch = r.f32();
        player.yaw = r.f32();
        for (int slot = 0; slot < Inventory::SLOTS; ++slot) {
            const auto id = static_cast<std::int16_t>(r.varint());
            const int count = r.u8();
            const auto damage = static_cast<std::uint16_t>(version >= 4 ? r.varuint() : 0);
            if (count > 0 && world::items().find(id)) {  // предмет могли прибрати з гри
                player.inventory.put(slot, id, std::min(count, world::items().maxStack(id)), damage);
            }
        }
        if (version >= 2) {
            player.mode = r.u8() == 0 ? GameMode::SURVIVAL : GameMode::CREATIVE;
        }
        if (version >= 3) {
            player.health = std::clamp<int>(r.u8(), 1, MAX_HEALTH);
        }
        return player;
    }
}  // namespace gc::game
