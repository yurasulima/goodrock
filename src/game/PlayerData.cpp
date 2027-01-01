#include "PlayerData.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

#include "core/BinaryStream.hpp"
#include "world/item/Items.hpp"

namespace gc::game {
    namespace {
        constexpr std::uint8_t VERSION = 8;  // збільшити, якщо зміниться формат

        bool isGood(const core::Vec3& p) {
            constexpr float LIMIT = 30'000'000.f;
            // нижче світу опиняється той, хто провалився: повернемо його на спавн
            return std::abs(p.x) <= LIMIT && std::abs(p.z) <= LIMIT && p.y >= -64.f && p.y <= 1000.f;
        }

        void writeStack(core::BinaryWriter& w, const ItemStack& stack) {
            w.varint(stack.id);
            w.u8(stack.count);
            w.varuint(stack.damage);  // з'явилося у версії 4
            w.varint(stack.map);      // у версії 7
        }

        ItemStack readStack(core::BinaryReader& r, int version) {
            const auto id = static_cast<std::int16_t>(r.varint());
            const int count = r.u8();
            const auto damage = static_cast<std::uint16_t>(version >= 4 ? r.varuint() : 0);
            const auto map = version >= 7 ? r.varint() : 0;
            if (count == 0 || !world::items().find(id)) {
                return {};
            }
            return {.id = id,
                    .count = static_cast<std::uint8_t>(std::min(count, world::items().maxStack(id))),
                    .stackId = world::nextStackId(),
                    .damage = damage,
                    .map = map};
        }

    }  // namespace

    PlayerData newPlayer() {
        PlayerData player;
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
            writeStack(w, inventory.at(slot));
        }
        w.u8(static_cast<std::uint8_t>(player.mode));    // з'явилося у версії 2
        w.u8(static_cast<std::uint8_t>(player.health));  // у версії 3
        w.u8(static_cast<std::uint8_t>(player.hunger.food));  // у версії 5
        w.f32(player.hunger.saturation);
        for (const auto& stack : player.enderChest) {  // у версії 6
            writeStack(w, stack);
        }
        w.boolean(player.spawnpoint.has_value());  // у версії 8
        if (player.spawnpoint) {
            w.blockPos(player.spawnpoint->x, player.spawnpoint->y, player.spawnpoint->z);
        }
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
            player.inventory.set(slot, readStack(r, version));
        }
        if (version >= 2) {
            player.mode = r.u8() == 0 ? GameMode::SURVIVAL : GameMode::CREATIVE;
        }
        if (version >= 3) {
            player.health = std::clamp<int>(r.u8(), 1, MAX_HEALTH);
        }
        if (version >= 5) {
            player.hunger.food = std::min<int>(r.u8(), Hunger::MAX);
            player.hunger.saturation = std::clamp(r.f32(), 0.f, static_cast<float>(player.hunger.food));
        }
        if (version >= 6) {
            for (auto& stack : player.enderChest) {
                stack = readStack(r, version);
            }
        }
        if (version >= 8 && r.boolean()) {
            auto& spawnpoint = player.spawnpoint.emplace();
            spawnpoint.x = static_cast<int>(r.varint());
            spawnpoint.y = static_cast<int>(r.varint());
            spawnpoint.z = static_cast<int>(r.varint());
        }
        return player;
    }
}  // namespace gc::game
