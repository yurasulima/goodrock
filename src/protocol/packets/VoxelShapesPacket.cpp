#include "VoxelShapesPacket.hpp"

#include <cstddef>
#include <cstdint>

#include "protocol/VanillaVoxelShapes.hpp"

namespace gc::protocol {

    // без цих форм клієнт не знає колізій блоків, які на них посилаються
    void VoxelShapesPacket::write(BinaryWriter& writer) const {
        writer.varuint(VOXEL_SHAPE_COUNT);
        BinaryReader shapes{vanillaVoxelShapes()};
        for (std::size_t i = 0; i < VOXEL_SHAPE_COUNT; ++i) {
            writer.bytes(shapes.bytes(3));  // розміри x, y, z
            const auto cells = shapes.bytes(shapes.u8());
            writer.varuint(cells.size());
            writer.bytes(cells);
            for (int axis = 0; axis < 3; ++axis) {
                const auto edges = shapes.bytes(shapes.u8());
                writer.varuint(edges.size());
                for (const auto edge : edges) {
                    writer.f32(static_cast<float>(edge) / 16.f);
                }
            }
        }

        const auto names = vanillaVoxelShapeNames();
        writer.varuint(names.size());
        for (const auto& [name, shape] : names) {
            writer.string(name);
            writer.le(shape);
        }
        writer.le(std::uint16_t{0});  // своїх форм немає
    }

}  // namespace gc::protocol
