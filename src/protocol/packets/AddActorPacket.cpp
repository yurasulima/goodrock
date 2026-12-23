#include "AddActorPacket.hpp"

namespace gc::protocol {

    void AddActorPacket::write(BinaryWriter& writer) const {
        writer.varint(static_cast<std::int64_t>(entityId_));  // unique id
        writer.varuint(entityId_);                            // runtime id
        writer.string(type_);
        writer.vec3(position_);
        writer.vec3({});          // швидкість
        writer.f32(0.f);          // pitch
        writer.f32(0.f);          // yaw
        writer.f32(0.f);          // head yaw
        writer.f32(0.f);          // body yaw
        writer.varuint(0);        // атрибути
        writer.varuint(0);        // metadata
        writer.varuint(0);        // int properties
        writer.varuint(0);        // float properties
        writer.varuint(0);        // links
        writer.boolean(false);    // не сидить на блоці (нове в 1.26.60)
    }

}  // namespace gc::protocol