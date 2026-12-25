#include "Blocks.hpp"

#include "BlockRegistry.hpp"
#include "vanilla/Vanilla.hpp"

namespace gc::world {
    BlockRegistry vanillaBlocks() {
        BlockRegistry registry;
        addConstruction(registry);
        addNature(registry);
        addItems(registry);
        addTechnical(registry);
        return registry;
    }
}  // namespace gc::world
