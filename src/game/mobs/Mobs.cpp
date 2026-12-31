#include "Mobs.hpp"

namespace gc::game {
    // кожна у своєму файлі поруч
    void addZombie(MobRegistry& mobs);
    void addSheep(MobRegistry& mobs);

    const MobRegistry& mobs() {
        static const MobRegistry registry = [] {
            MobRegistry all;
            addZombie(all);
            addSheep(all);
            return all;
        }();
        return registry;
    }
}  // namespace gc::game