#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>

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
        // false: зміни в чанках не переживають вивантаження, чанк щоразу генерується заново
        virtual bool keepsChanges() const {
            return true;
        }
    };

    using GeneratorFactory = std::function<std::shared_ptr<const Generator>(std::uint32_t seed)>;

    // Генератори, з яких можна вибрати світ. "hills" є завжди, решту додають моди
    class Generators {
    public:
        Generators();

        // std::invalid_argument, якщо така назва вже зайнята
        void add(const std::string& name, GeneratorFactory make);
        // std::invalid_argument, якщо такого генератора немає
        std::shared_ptr<const Generator> make(const std::string& name, std::uint32_t seed) const;

    private:
        std::map<std::string, GeneratorFactory> factories_;
    };

    // вбудований генератор, без модів
    std::shared_ptr<const Generator> makeGenerator(const std::string& name, std::uint32_t seed);
}  // namespace gc::world
