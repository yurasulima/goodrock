#include "Containers.hpp"

#include <array>
#include <string_view>
#include <variant>

namespace gc::game {
    namespace {
        const world::Container* dataAt(const world::BlockStorage& blocks, BlockPos at) {
            const auto* entity = blocks.entity(at.x, at.y, at.z);
            return entity ? std::get_if<world::Container>(entity) : nullptr;
        }

        void setPair(world::BlockStorage& blocks, BlockPos at, int x, int z) {
            if (auto* entity = blocks.editEntity(at.x, at.y, at.z)) {
                auto& container = std::get<world::Container>(*entity);
                container.pairX = static_cast<std::int8_t>(x);
                container.pairZ = static_cast<std::int8_t>(z);
            }
        }

        // ставимо той самий блок ще раз, щоб клієнти отримали нові дані скрині
        void refresh(world::BlockStorage& blocks, BlockPos at) {
            blocks.setBlock(at.x, at.y, at.z, blocks.getBlock(at.x, at.y, at.z));
        }

        // Крок до сусіда, що ліворуч від гравця, який дивиться на скриню спереду.
        // Порожньо, якщо цей блок не зростається
        std::optional<BlockPos> leftOf(const world::BlockStorage& blocks, BlockPos at) {
            struct Side {
                std::string_view facing;
                BlockPos left;
            };
            static constexpr std::array<Side, 4> SIDES{
                    {{"north", {1, 0, 0}}, {"east", {0, 0, 1}}, {"south", {-1, 0, 0}}, {"west", {0, 0, -1}}}};
            const auto& types = blocks.types();
            const auto* block = types.find(blocks.getBlock(at.x, at.y, at.z));
            if (!block || !types.has<world::Pairs>(*block)) {
                return std::nullopt;
            }
            for (const auto& [facing, left] : SIDES) {
                if (types.with(*block, {{"minecraft:cardinal_direction", facing}}) == block->hash) {
                    return left;
                }
            }
            return std::nullopt;
        }

        // друга половина; порожньо, якщо її немає або вона нас не визнає
        std::optional<BlockPos> pairOf(const world::BlockStorage& blocks, BlockPos at) {
            const auto* half = dataAt(blocks, at);
            if (!half || !half->isPaired()) {
                return std::nullopt;
            }
            const BlockPos other{at.x + half->pairX, at.y, at.z + half->pairZ};
            const auto* second = dataAt(blocks, other);
            if (!second || second->pairX != -half->pairX || second->pairZ != -half->pairZ) {
                return std::nullopt;
            }
            return other;
        }
    }  // namespace

    std::optional<ContainerBlocks> containerAt(const world::BlockStorage& blocks, BlockPos at) {
        if (!blocks.entity(at.x, at.y, at.z)) {
            return std::nullopt;
        }
        const auto other = pairOf(blocks, at);
        const auto left = leftOf(blocks, at);
        if (!other || !left) {
            return ContainerBlocks{.left = at, .right = std::nullopt};
        }
        const bool otherIsLeft = *other == BlockPos{at.x + left->x, at.y, at.z + left->z};
        return otherIsLeft ? ContainerBlocks{.left = *other, .right = at} : ContainerBlocks{.left = at, .right = other};
    }

    void joinChest(world::BlockStorage& blocks, BlockPos at) {
        const auto left = leftOf(blocks, at);
        if (!left) {
            return;
        }
        for (const int side : {1, -1}) {  // ліворуч, потім праворуч
            const int dx = left->x * side;
            const int dz = left->z * side;
            const BlockPos other{at.x + dx, at.y, at.z + dz};
            // однаковий хеш: та сама скриня, що дивиться туди ж
            const bool same = blocks.getBlock(other.x, other.y, other.z) == blocks.getBlock(at.x, at.y, at.z);
            if (same && dataAt(blocks, other) && !pairOf(blocks, other)) {
                setPair(blocks, at, dx, dz);
                setPair(blocks, other, -dx, -dz);
                refresh(blocks, other);
                return;
            }
        }
    }

    bool isEnderChest(const world::BlockStorage& blocks, BlockPos at) {
        const auto* entity = blocks.entity(at.x, at.y, at.z);
        return entity && std::holds_alternative<world::EnderChest>(*entity);
    }

    void splitChest(world::BlockStorage& blocks, BlockPos at) {
        if (const auto other = pairOf(blocks, at)) {
            setPair(blocks, at, 0, 0);
            setPair(blocks, *other, 0, 0);
            refresh(blocks, *other);
        }
    }
}  // namespace gc::game
