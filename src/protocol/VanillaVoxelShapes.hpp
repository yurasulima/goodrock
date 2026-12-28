#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace gc::protocol {
    struct VoxelShapeName {
        std::string_view name;
        std::uint16_t shape;  // номер форми
    };

    inline constexpr std::size_t VOXEL_SHAPE_COUNT = 287;

    // усі форми поспіль, розкладку описано в .cpp
    std::span<const std::uint8_t> vanillaVoxelShapes();
    std::span<const VoxelShapeName> vanillaVoxelShapeNames();
}  // namespace gc::protocol
