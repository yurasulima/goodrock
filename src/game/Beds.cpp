#include "Beds.hpp"

#include <array>
#include <cmath>
#include <cstddef>

#include "Placement.hpp"
#include "entity/Bounds.hpp"
#include "entity/Components.hpp"

namespace gc::game {
    namespace {
        // крок від ніг до узголів'я; номери ті самі, що у direction і quarterOf: південь, захід, північ, схід
        constexpr std::array<core::BlockPos, 4> STEPS{{{0, 0, 1}, {-1, 0, 0}, {0, 0, -1}, {1, 0, 0}}};
    }  // namespace

    bool isBedtime(std::int64_t time) {
        const auto hour = time % DAY_LENGTH;
        return hour >= 12'542 && hour < 23'460;  // як у ванілі за ясної погоди
    }

    core::BlockPos headFor(core::BlockPos at, float yaw) {
        const auto& step = STEPS.at(static_cast<std::size_t>(quarterOf(yaw)));
        return {at.x + step.x, at.y, at.z + step.z};
    }

    std::optional<core::BlockPos> otherBedHalf(const world::BlockStorage& blocks, core::BlockPos at) {
        const auto& types = blocks.types();
        const auto* half = types.find(blocks.getBlock(at.x, at.y, at.z));
        if (!half || !types.has<world::Bed>(*half)) {
            return std::nullopt;
        }
        const bool isHead = types.isOn(*half, "head_piece_bit");
        const auto& step = STEPS.at(static_cast<std::size_t>(types.valueOf(*half, "direction")));
        const int sign = isHead ? -1 : 1;
        const core::BlockPos other{at.x + step.x * sign, at.y, at.z + step.z * sign};
        if (blocks.getBlock(other.x, other.y, other.z) != types.with(*half, {{"head_piece_bit", !isHead}})) {
            return std::nullopt;
        }
        return other;
    }

    std::optional<core::BlockPos> bedHead(const world::BlockStorage& blocks, core::BlockPos at) {
        const auto other = otherBedHalf(blocks, at);
        if (!other) {
            return std::nullopt;
        }
        const auto& types = blocks.types();
        const auto* half = types.find(blocks.getBlock(at.x, at.y, at.z));
        return types.isOn(*half, "head_piece_bit") ? std::optional{at} : other;
    }

    bool placeBed(World& world, core::BlockPos at, const world::Block& bed, float yaw) {
        constexpr entity::Box BED{.maxY = 0.5625f};
        auto& blocks = world.blocks();
        const auto& types = blocks.types();
        const auto head = headFor(at, yaw);
        for (const auto& half : {at, head}) {
            if (!isReplaceable(blocks, half.x, half.y, half.z) || !blocks.isSolid(half.x, half.y - 1, half.z) ||
                entity::isOccupied(world.registry(), half.x, half.y, half.z, BED)) {
                return false;
            }
        }
        const std::int32_t direction = quarterOf(yaw);
        const auto half = [&](bool isHead) {
            return types.with(bed, {{"direction", direction}, {"head_piece_bit", isHead}});
        };
        // спершу узголів'я: воно може потрапити в незавантажений чанк, тоді й ніг не ставимо
        return blocks.setBlock(head.x, head.y, head.z, half(true)) && blocks.setBlock(at.x, at.y, at.z, half(false));
    }

    std::optional<core::BlockPos> spotNearBed(const world::BlockStorage& blocks, core::BlockPos head) {
        const auto foot = otherBedHalf(blocks, head);
        if (!foot) {
            return std::nullopt;
        }
        const auto isFree = [&](const core::BlockPos& at) {
            return !blocks.isSolid(at.x, at.y, at.z) && !blocks.isSolid(at.x, at.y + 1, at.z) &&
                   blocks.isSolid(at.x, at.y - 1, at.z);
        };
        for (const auto& half : {*foot, head}) {
            for (int dx = -1; dx <= 1; ++dx) {
                for (int dz = -1; dz <= 1; ++dz) {
                    const core::BlockPos spot{half.x + dx, half.y, half.z + dz};
                    if (isFree(spot)) {
                        return spot;
                    }
                }
            }
        }
        const core::BlockPos onTop{head.x, head.y + 1, head.z};
        return isFree(onTop) ? std::optional{onTop} : std::nullopt;
    }

    bool isMonsterNear(const World& world, core::BlockPos head) {
        const auto view = world.registry().view<const entity::Hunts, const entity::Position>(entt::exclude<entity::Dying>);
        for (const auto e : view) {
            const auto& at = view.get<const entity::Position>(e);
            if (std::abs(at.x - static_cast<float>(head.x)) <= 8.f && std::abs(at.y - static_cast<float>(head.y)) <= 5.f &&
                std::abs(at.z - static_cast<float>(head.z)) <= 8.f) {
                return true;
            }
        }
        return false;
    }
}  // namespace gc::game