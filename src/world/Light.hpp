#pragma once

#include "BlockStorage.hpp"
#include "core/Types.hpp"

// Світло не зберігається: рахуємо його в одній точці й лише тоді, коли хтось питає.
// Обидві функції віддають від 0 до 15, як у ванілі; у непрозорому блоці завжди 0
namespace gc::world {
    // світло від факелів, світлокаменю тощо
    int blockLight(const BlockStorage& blocks, core::BlockPos at);
    // світло неба опівдні; ніч і погоду враховує той, хто питає
    int skyLight(const BlockStorage& blocks, core::BlockPos at);
}  // namespace gc::world
