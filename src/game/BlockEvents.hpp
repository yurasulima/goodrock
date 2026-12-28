#pragma once

#include <cstdint>
#include <variant>

#include "core/Types.hpp"

// Що сталося з блоками, поки працювали правила гри. Самі правила не знають ні про пакети, ні про гравців поруч:
// вони лише записують подію у World::events(), а Server перетворює її на пакети
namespace gc::game {
    // блок зламали: частинки й звук
    struct BlockBroken {
        core::BlockPos at;
        std::int32_t block;      // що тут було
        bool collapsed = false;  // не ламали навмисно: зникла опора
    };

    enum class Sound { DOOR_OPEN, DOOR_CLOSE, TRAPDOOR_OPEN, TRAPDOOR_CLOSE, ITEM_USED, BUCKET_FILL, BUCKET_EMPTY, FART };

    struct SoundMade {
        core::BlockPos at;
        Sound sound;
        std::int32_t block;  // що звучить: дерево й мідь скриплять по-різному
    };

    using BlockEvent = std::variant<BlockBroken, SoundMade>;
}  // namespace gc::game
