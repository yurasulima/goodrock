#pragma once

#include <cstdint>
#include <memory>
#include <string_view>
#include <vector>

#include "core/Types.hpp"
#include "world/Chunk.hpp"

namespace gc::world {
    // Звідки береться новий чанк. Той самий сід завжди дає той самий світ,
    // у якому б порядку не генерувалися чанки. Усі методи можна викликати з різних потоків
    class Generator {
    public:
        virtual ~Generator() = default;

        virtual Chunk generate(int cx, int cz) const = 0;
        // y найвищого блока землі в цій точці
        virtual int surfaceHeight(int x, int z) const = 0;
        // де з'являються гравці: блок, у якому їхні ноги
        virtual core::BlockPos spawn() const = 0;
    };

    // Генератор за назвою, поки є лише "hills"; std::invalid_argument, якщо такого немає.
    // Новий генератор додається одним рядком у Generator.cpp
    std::shared_ptr<const Generator> makeGenerator(std::string_view name, std::uint32_t seed);
    std::vector<std::string_view> generatorNames();
}  // namespace gc::world
