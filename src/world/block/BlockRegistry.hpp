#pragma once

#include <cstdint>
#include <entt/entity/registry.hpp>
#include <initializer_list>
#include <span>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "BlockProperty.hpp"
#include "world/item/Tool.hpp"

namespace gc::world {
    // вид блока: «дубова колода», спільне для всіх її поворотів
    struct BlockType {
        std::string_view name;
    };

    // компонент: блок можна викопати; без нього зламати не можна
    struct Mineable {
        float hardness;
        ToolKind tool = ToolKind::NONE;  // чим копати швидше
        ToolTier tier = ToolTier::HAND;  // найгірший рівень, з яким щось випаде
    };
    // компонент: чи можна на блоці стояти; без нього блок твердий
    struct Collision {
        bool solid;
    };
    // компонент: блок час від часу змінюється сам, від випадкового тіка
    struct RandomTicks {};

    // компонент: грядка; потребує єдиної властивості moisturized_amount
    struct Farmland {};
    // компонент: що випадає замість самого блока; порожнє ім'я: нічого
    struct Loot {
        std::string_view item;
        float chance = 1.f;  // 1 випадає завжди, 0.125 в одному випадку з восьми
        int count = 1;
    };
    // компонент: тримається за блок під собою; без нього випадає
    struct NeedsGround {};
    // компонент: росте на грядці; потребує єдиної властивості growth. Достигла дає врожай і насіння,
    // молода лише одну насінину
    struct Crop {
        std::string_view seeds;
    };
    // компонент: блок лягає вздовж осі тієї грані, по якій клацнули; потребує властивості pillar_axis
    struct Pillar {};
    // компонент: факел на підлозі або стіні; потребує єдиної властивості torch_facing_direction
    struct Torch {};
    // компонент: клік відкриває й закриває блок; потребує властивості open_bit.
    // Крізь відкритий можна пройти
    struct Opens {};
    // компонент: у блоці лежать предмети
    struct Holds {
        int slots;
    };
    // компонент: ендер-скриня, кожен гравець бачить у ній свої предмети
    struct HoldsPersonal {};
    // компонент: рамка на стіні, показує один предмет; потребує facing_direction та item_frame_map_bit
    struct Displays {};

    // компонент: табличка, зберігає текст
    struct HoldsText {};

    // компонент: блок повертається лицем до гравця; потребує minecraft:cardinal_direction
    struct FacesPlayer {};
    // компонент: піч; холодна й розпалена це два різні види блоків, а дані в них спільні
    struct Smelter {
        std::string_view cold, hot;

        bool operator==(const Smelter&) const = default;
    };
    // компонент: два такі блоки поруч стають одним великим
    struct Pairs {};
    // компонент: ставиться як люк; потребує властивостей direction і upside_down_bit
    struct Trapdoor {};
    struct Stairs {};
    // компонент: двері з двох половин, як їх ставити й ламати, знає game/Doors.hpp
    struct Door {};
    // компонент: ліжко з двох половин, усе про нього знає game/Beds.hpp; потребує direction та head_piece_bit
    struct Bed {};
    // компонент: полублок; потребує єдиної властивості minecraft:vertical_half. Дві половини стають блоком doubled
    struct Slab {
        std::string_view doubled;
    };


    // компонент: зрідка випадає інший предмет замість звичайного
    struct RareLoot {
        std::string_view item;
        float chance;
    };
    // компонент: портал у Незер; потребує властивості portal_axis. Усе про нього знає game/Portals.hpp
    struct Portal {};

    // компонент: паркан, чіпляється до сусідів; потребує чотирьох властивостей minecraft:connection_*
    struct Fence {};
    // компонент: кам'яний забір; потребує чотирьох властивостей wall_connection_type_* та wall_post_bit
    struct Wall {};
    // компонент: хвіртка; потребує minecraft:cardinal_direction, open_bit та in_wall_bit
    struct FenceGate {};

    // компонент: скляна панель, чіпляється до сусідів; потребує чотирьох властивостей minecraft:connection_*
    struct Pane {};

    // компонент: листя, паркани до нього не чіпляються
    struct Leaves {};
    // компонент: земля, у якій приживається саджанець
    struct Soil {};
    // компонент: ставиться лише на Soil
    struct NeedsSoil {};
    // компонент: на місце цього блока можна поставити інший
    struct Replaceable {};
    // компонент: сухий бетон; від води поруч стає блоком into
    struct Hardens {
        std::string_view into;
    };

    // компонент: вода, стояча чи текуча; потребує єдиної властивості liquid_depth
    struct Liquid {};

    // компонент: може стояти у воді, не витісняючи її; двері й люки вміють це й без нього
    struct Waterloggable {};
    // компонент: блок світиться; level від 1 до 15
    struct Glows {
        int level;
    };
    // компонент: крізь твердий блок видно, тож і світло проходить. Сходам, парканам, дверям тощо він не потрібен
    struct Transparent {};
    // один стан виду: «дубова колода, що лежить уздовж x»
    struct Block {
        entt::entity type;
        std::int32_t hash;
        int index;   // місце серед станів свого виду
        bool solid;  // копія з Collision: фізика питає це щотіка
        bool opaque;  // не пропускає світло
        int glow;     // скільки світла дає сам, від 0 до 15
    };
    // вікно, яке бачить гравець, числа з протоколу
    enum class WindowType : std::uint8_t {
        CHEST = 0,
        WORKBENCH = 1,
        FURNACE = 2,
    };

    // компонент: клік по блоку показує вікно
    struct OpensWindow {
        WindowType type;
    };
    // Заповнюється до старту сервера, далі тільки читається
    class BlockRegistry {
    public:
        // новий вид без властивостей: add("minecraft:glass", Mineable{0.3f}, Loot{})
        template <class... Components>
        entt::entity add(std::string_view name, const Components&... components) {
            return create(name, {}, components...);
        }

        // Новий вид з усіма станами: add("minecraft:oak_log", {PILLAR_AXIS}, Mineable{2.f}).
        // Властивості мають іти за алфавітом; std::logic_error, якщо такий блок уже є
        template <class... Components>
        entt::entity add(std::string_view name, std::initializer_list<BlockProperty> properties,
                         const Components&... components) {
            return create(name, std::span{properties.begin(), properties.size()}, components...);
        }

        // nullptr, якщо такого блока немає в реєстрі
        const Block* find(std::int32_t hash) const;

        // перший стан виду з таким ім'ям: його ставить предмет; nullptr, якщо виду немає
        const Block* find(std::string_view name) const;

        // невідомий блок вважаємо твердим
        bool isSolid(std::int32_t hash) const;

        // компонент виду; nullptr, якщо його немає
        template <class Component>
        const Component* get(const Block& block) const {
            return types_.try_get<Component>(block.type);
        }

        // чи є компонент; для компонентів без полів, як Pillar
        template <class Component>
        bool has(const Block& block) const {
            return types_.all_of<Component>(block.type);
        }

        // Хеш того самого блока з іншими властивостями: with(log, {{"pillar_axis", "x"}}).
        // Властивість чи значення, яких у нього немає, пропускає
        std::int32_t with(const Block& block, std::initializer_list<BlockState> changes) const;
        // той самий стан іншого виду; властивості в обох видів мають бути однакові
        std::int32_t sameState(const Block& block, const Block& other) const;
        // чи увімкнена властивість-прапорець: isOn(door, "open_bit"); false, якщо її немає
        bool isOn(const Block& block, std::string_view flag) const;
        // яке за рахунком значення має властивість; 0, якщо її немає. Для number це саме число
        int valueOf(const Block& block, std::string_view key) const;
        // текстове значення властивості; порожньо, якщо властивості немає
        std::string propertyValue(const Block& block, std::string_view key) const;
    private:
        // усі стани виду; хеш стоїть на місці Block::index
        struct States {
            std::vector<BlockProperty> properties;
            std::vector<std::int32_t> hashes;
        };

        template <class... Components>
        entt::entity create(std::string_view name, std::span<const BlockProperty> properties,
                            const Components&... components) {
            const auto type = types_.create();
            types_.emplace<BlockType>(type, name);
            (types_.emplace<Components>(type, components), ...);
            addStates(type, name, properties);
            return type;
        }

        // по стану на кожне поєднання значень
        void addStates(entt::entity type, std::string_view name, std::span<const BlockProperty> properties);

        entt::registry types_;  // сутність тут це вид блока, а не блок у світі
        std::unordered_map<std::int32_t, Block> states_;
        std::unordered_map<std::string_view, std::int32_t> firstStates_;
    };

    BlockRegistry vanillaBlocks();
}  // namespace gc::world
