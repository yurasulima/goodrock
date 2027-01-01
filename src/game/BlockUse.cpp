#include "BlockUse.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include "Stairs.hpp"
#include "BlockBreak.hpp"
#include "Containers.hpp"
#include "Doors.hpp"
#include "Frames.hpp"
#include "Placement.hpp"
#include "entity/Bounds.hpp"
#include "world/block/Blocks.hpp"
#include "world/item/Items.hpp"
#include "Fences.hpp"
#include "Torches.hpp"
#include "Beds.hpp"
#include "Portals.hpp"
namespace gc::game {
    namespace {
        // Кожне правило відповідає nullopt, якщо клік не про нього: тоді пробуємо наступне
        using Answer = std::optional<UseOutcome>;

        const world::Block* clickedBlock(const World& world, const BlockUse& use) {
            return world.blocks().types().find(world.blocks().getBlock(use.at.x, use.at.y, use.at.z));
        }
        // запальничка: клік по рамці з обсидіану зсередини запалює портал
        Answer useIgniter(World& world, const BlockUse& use) {
            const auto* item = world::items().find(use.item);
            if (!item || !world::items().has<world::Ignites>(*item)) {
                return std::nullopt;
            }
            const auto side = SIDES.at(static_cast<std::size_t>(use.face));
            const core::BlockPos beside{use.at.x + side.x, use.at.y + side.y, use.at.z + side.z};
            if (!lightPortal(world, beside)) {
                return UseOutcome{UseResult::REFUSED, {beside}};  // блока вогню ще немає
            }
            const auto lit = world.blocks().getBlock(beside.x, beside.y, beside.z);
            world.events().push_back(SoundMade{.at = beside, .sound = Sound::IGNITE, .block = lit});
            return UseOutcome{UseResult::TOOL_WORN};
        }
        Answer openBlock(World& world, const BlockUse& use) {
            auto& blocks = world.blocks();
            const auto& types = blocks.types();
            const auto* block = clickedBlock(world, use);
            if (!block) {
                return std::nullopt;
            }
            const bool window = types.has<world::OpensWindow>(*block);
            if (!window && !types.has<world::Opens>(*block)) {
                return std::nullopt;
            }
            // навпочіпки з предметом у руці: гравець хоче поставити щось поруч, а не відкрити
            if (use.sneaking && use.item != 0) {
                return std::nullopt;
            }
            if (window) {
                return UseOutcome{UseResult::WINDOW};
            }

            const auto [x, y, z] = use.at;
            const bool open = !types.isOn(*block, "open_bit");
            auto changed = types.with(*block, {{"open_bit", open}});
            const bool isGate = types.has<world::FenceGate>(*block);
            // хвіртка відчиняється від гравця: якщо дивиться на нього, розвертаємо
            if (isGate && open && types.valueOf(*block, "minecraft:cardinal_direction") == (quarterOf(use.yaw) + 2) % 4) {
                const auto turned = placedState(types, block->hash, {.face = 1, .upperHalf = false, .yaw = use.yaw});
                changed = types.with(*types.find(turned), {{"open_bit", true}});
            }


            if (const auto other = otherHalf(blocks, x, y, z)) {
                const auto* half = types.find(blocks.getBlock(x, *other, z));
                blocks.setBlock(x, *other, z, types.with(*half, {{"open_bit", open}}));
            }
            blocks.setBlock(x, y, z, changed);
            updateFences(blocks, use.at);  // люк, що лежав на кам'яному заборі, більше його не накриває

            auto sound = open ? Sound::TRAPDOOR_OPEN : Sound::TRAPDOOR_CLOSE;
            if (types.has<world::Door>(*block)) {
                sound = open ? Sound::DOOR_OPEN : Sound::DOOR_CLOSE;
            } else if (isGate) {
                sound = open ? Sound::GATE_OPEN : Sound::GATE_CLOSE;
            }
            world.events().push_back(SoundMade{.at = use.at, .sound = sound, .block = changed});
            return UseOutcome{UseResult::DONE};
        }
        Answer useBed(World& world, const BlockUse& use) {
            const auto* block = clickedBlock(world, use);
            if (!block || !world.blocks().types().has<world::Bed>(*block) || (use.sneaking && use.item != 0)) {
                return std::nullopt;
            }
            // кнопку тримають: не повторюємо те саме щотіка
            return UseOutcome{use.repeated ? UseResult::NOTHING : UseResult::BED};
        }
        // minecraft:oak_log -> minecraft:stripped_oak_log; порожньо, якщо це не колода або вже обтесана
        std::optional<std::int32_t> stripped(const world::BlockRegistry& types, const world::Block& block) {
            if (!types.has<world::Pillar>(block)) {
                return std::nullopt;
            }
            std::string name{types.get<world::BlockType>(block)->name};
            name.insert(name.find(':') + 1, "stripped_");
            const auto* result = types.find(name);
            return result ? std::optional{types.sameState(block, *result)} : std::nullopt;
        }

        // у що мотика перетворює землю
        std::optional<std::string_view> tilled(std::string_view name) {
            if (name == "minecraft:coarse_dirt") {
                return "minecraft:dirt";
            }
            if (name == "minecraft:dirt" || name == "minecraft:grass_block" || name == "minecraft:grass_path") {
                return "minecraft:farmland";
            }
            return std::nullopt;
        }

        // у що лопата перетворює землю
        std::optional<std::string_view> flattened(std::string_view name) {
            if (name == "minecraft:dirt" || name == "minecraft:grass_block") {
                return "minecraft:grass_path";
            }
            return std::nullopt;
        }

        // сокира обтісує колоду, лопата робить стежку, мотика грядку
        Answer workWithTool(World& world, const BlockUse& use) {
            auto& blocks = world.blocks();
            const auto& types = blocks.types();
            const auto* block = clickedBlock(world, use);
            if (!use.tool || !block) {
                return std::nullopt;
            }
            const auto [x, y, z] = use.at;

            std::optional<std::int32_t> changed;
            if (use.tool->kind == world::ToolKind::AXE) {
                changed = stripped(types, *block);
            } else if (use.tool->kind == world::ToolKind::SHOVEL || use.tool->kind == world::ToolKind::HOE) {
                // землю обробляють не знизу і лише якщо зверху нічого не стоїть
                const bool reachable = use.face != 0 && blocks.getBlock(x, y + 1, z) == world::airBlock();
                const auto name = types.get<world::BlockType>(*block)->name;
                const auto result = use.tool->kind == world::ToolKind::HOE ? tilled(name) : flattened(name);
                if (reachable && result) {
                    changed = types.find(*result)->hash;
                }
            }
            if (!changed) {
                return std::nullopt;
            }
            blocks.setBlock(x, y, z, *changed);
            world.events().push_back(SoundMade{.at = use.at, .sound = Sound::ITEM_USED, .block = *changed});
            return UseOutcome{UseResult::TOOL_WORN};
        }

        Answer plantSeeds(World& world, const BlockUse& use) {
            const auto* item = world::items().find(use.item);
            const auto* seeds = item ? world::items().get<world::Plants>(*item) : nullptr;
            if (!seeds) {
                return std::nullopt;
            }
            auto& blocks = world.blocks();
            const auto& types = blocks.types();
            const auto* ground = clickedBlock(world, use);
            const core::BlockPos above{use.at.x, use.at.y + 1, use.at.z};
            // сіють лише згори, на грядку, над якою порожньо
            if (use.face != 1 || !ground || !types.has<world::Farmland>(*ground) ||
                blocks.getBlock(above.x, above.y, above.z) != world::airBlock()) {
                return UseOutcome{UseResult::REFUSED, {above}};
            }
            const auto crop = types.find(seeds->crop)->hash;  // перший стан: щойно посіяна
            blocks.setBlock(above.x, above.y, above.z, crop);
            world.events().push_back(SoundMade{.at = above, .sound = Sound::ITEM_USED, .block = crop});
            return UseOutcome{UseResult::ITEM_SPENT};
        }

        // номер відра з такою рідиною; 0, якщо такого немає
        std::int16_t bucketWith(std::string_view liquid) {
            for (const auto& item : world::items().all()) {
                const auto* bucket = world::items().get<world::Bucket>(item);
                if (bucket && bucket->liquid == liquid) {
                    return item.id;
                }
            }
            return 0;
        }

        // порожнє відро: набирає джерело, саме чи з мокрого блока
        Answer fillBucket(World& world, const BlockUse& use, const world::Block& clicked) {
            auto& blocks = world.blocks();
            const auto& types = blocks.types();
            const auto [x, y, z] = use.at;
            const bool isLiquid = types.has<world::Liquid>(clicked);
            const auto* liquid = isLiquid ? &clicked : types.find(blocks.getLiquid(x, y, z));
            if (!liquid || !types.has<world::Liquid>(*liquid) || liquid->index != 0) {
                return std::nullopt;  // не вода або течія: її відром не набрати
            }
            const auto filled = bucketWith(types.get<world::BlockType>(*liquid)->name);
            if (filled == 0) {
                return std::nullopt;
            }
            if (isLiquid) {
                blocks.setBlock(x, y, z, world::airBlock());
            } else {
                blocks.setLiquid(x, y, z, world::airBlock());
            }
            world.events().push_back(SoundMade{.at = use.at, .sound = Sound::BUCKET_FILL, .block = liquid->hash});
            return UseOutcome{.result = UseResult::ITEM_SWAPPED, .newItem = filled};
        }

        // виливає рідину в цю клітинку; false, якщо їй тут немає місця
        bool pour(World& world, core::BlockPos at, std::int32_t liquid) {
            auto& blocks = world.blocks();
            const auto& types = blocks.types();
            if (blocks.setLiquid(at.x, at.y, at.z, liquid)) {
                return true;  // скриня чи листя просто стали мокрими
            }
            const auto* block = types.find(blocks.getBlock(at.x, at.y, at.z));
            if (block && isWashable(types, *block)) {
                washAway(world, at);
            }
            return isReplaceable(blocks, at.x, at.y, at.z) && blocks.setBlock(at.x, at.y, at.z, liquid);
        }

        // порожнє відро набирає воду, повне виливає: у сам блок, якщо вона туди влізе, інакше поруч
        Answer useBucket(World& world, const BlockUse& use) {
            const auto* item = world::items().find(use.item);
            const auto* bucket = item ? world::items().get<world::Bucket>(*item) : nullptr;
            const auto* clicked = clickedBlock(world, use);
            if (!bucket || !clicked) {
                return std::nullopt;
            }
            const auto side = SIDES.at(static_cast<std::size_t>(use.face));
            const core::BlockPos beside{use.at.x + side.x, use.at.y + side.y, use.at.z + side.z};
            const UseOutcome refused{UseResult::REFUSED, {use.at, beside}};
            if (use.repeated) {
                return refused;  // інакше щойно набрана вода одразу вилилася б назад
            }
            if (bucket->liquid.empty()) {
                return fillBucket(world, use, *clicked);
            }

            const auto liquid = world.blocks().types().find(bucket->liquid)->hash;  // перший стан: джерело
            const bool isAir = clicked->hash == world::airBlock();  // до повітря не чіпляють
            if (isAir || (!pour(world, use.at, liquid) && !pour(world, beside, liquid))) {
                return refused;
            }
            world.events().push_back(SoundMade{.at = use.at, .sound = Sound::BUCKET_EMPTY, .block = liquid});
            return UseOutcome{.result = UseResult::ITEM_SWAPPED, .newItem = bucketWith("")};
        }

                // чи стоїть тут такий самий полублок, у якого вільна саме ця половина
        bool lacksHalf(const world::BlockStorage& blocks, core::BlockPos at, const world::Block& slab, bool upper) {
            const auto& types = blocks.types();
            const auto* there = types.find(blocks.getBlock(at.x, at.y, at.z));
            const int missing = upper ? 0 : 1;  // верхньої половини бракує нижньому полублоку, і навпаки
            return there && there->type == slab.type && types.valueOf(*there, "minecraft:vertical_half") == missing;
        }

        // доповнює такий самий полублок до цілого, а якщо його немає, стає в сусідню клітинку beside
        UseOutcome placeSlab(World& world, const BlockUse& use, core::BlockPos beside, bool attached,
                             const world::Block& slab) {
            auto& blocks = world.blocks();
            const auto& types = blocks.types();
            const Placement how{.face = use.face, .upperHalf = use.upperHalf, .yaw = use.yaw};

            auto at = beside;
            bool upper = takesUpperHalf(how);
            // клік згори по нижньому полублоку або знизу по верхньому: друга половина йде в нього самого
            const bool intoClicked = use.face <= 1 && lacksHalf(blocks, use.at, slab, !upper);
            if (intoClicked) {
                at = use.at;
                upper = !upper;
            }
            const bool joins = intoClicked || lacksHalf(blocks, at, slab, upper);
            const auto placed = joins ? types.find(types.get<world::Slab>(slab)->doubled)->hash
                                      : placedState(types, slab.hash, how);

            // гравцеві може завадити лише та половина, яку додаємо
            const float bottom = upper ? 0.5f : 0.f;
            const bool isFree = (joins || (attached && isReplaceable(blocks, at.x, at.y, at.z))) &&
                                !entity::isOccupied(world.registry(), at.x, at.y, at.z,
                                                    {.minY = bottom, .maxY = bottom + 0.5f});
            if (!isFree || !blocks.setBlock(at.x, at.y, at.z, placed)) {
                return {UseResult::REFUSED, {at}};
            }
            updateFences(blocks, at);
            return {UseResult::ITEM_SPENT};
        }

        // де саме в клітинці стоятиме блок: паркан, кам'яний забір і хвіртка тонкі, поруч із ними вміщається гравець
        entity::Box boxOf(const world::BlockRegistry& types, const world::Block& block) {
            constexpr float FROM = 0.375f;
            constexpr float TO = 0.625f;

            if (types.has<world::Pane>(block)) {
                return {.minX = 0.4375f, .minZ = 0.4375f, .maxX = 0.5625f, .maxZ = 0.5625f};
            }

            if (types.has<world::Fence>(block)) {
                return {.minX = FROM, .minZ = FROM, .maxX = TO, .maxZ = TO};
            }
            if (types.has<world::Wall>(block)) {
                return {.minX = 0.25f, .minZ = 0.25f, .maxX = 0.75f, .maxZ = 0.75f};
            }
            if (types.has<world::FenceGate>(block)) {
                return gateAlongX(types, block) ? entity::Box{.minZ = FROM, .maxZ = TO}
                : entity::Box{.minX = FROM, .maxX = TO};
            }
            return {};
        }


        UseOutcome placeBlock(World& world, const BlockUse& use) {
            const auto placed = world::items().blockOf(use.item);
            if (placed == 0) {
                return {UseResult::NOTHING};
            }
            auto& blocks = world.blocks();
            const auto& types = blocks.types();
            // клік по траві ставить блок на її місце, а не поруч
            const auto* clicked = clickedBlock(world, use);
            const bool overGrass =
                    clicked && types.has<world::Replaceable>(*clicked) && types.has<world::NeedsGround>(*clicked);
            // до повітря й води не чіпляють
            const bool attached = overGrass || !isReplaceable(blocks, use.at.x, use.at.y, use.at.z);
            const auto side = overGrass ? core::BlockPos{0, 0, 0} : SIDES.at(static_cast<std::size_t>(use.face));
            const core::BlockPos at{use.at.x + side.x, use.at.y + side.y, use.at.z + side.z};

            const auto* block = types.find(placed);
            if (block && types.has<world::Door>(*block)) {
                const bool onFloor = overGrass || use.face == 1;
                if (onFloor && attached && placeDoor(blocks, at.x, at.y, at.z, *block, use.yaw)) {
                    return {UseResult::ITEM_SPENT};
                }
                return {UseResult::REFUSED, {at, {at.x, at.y + 1, at.z}}};
            }
            if (block && types.has<world::Bed>(*block)) {
                if (attached && placeBed(world, at, *block, use.yaw)) {
                    return {UseResult::ITEM_SPENT};
                }
                return {UseResult::REFUSED, {at, headFor(at, use.yaw)}};
            }
            if (block && types.has<world::Slab>(*block)) {
                return placeSlab(world, use, at, attached, *block);
            }

            if (block && types.has<world::NeedsSoil>(*block)) {
                const auto* ground = types.find(blocks.getBlock(at.x, at.y - 1, at.z));
                if (!ground || !types.has<world::Soil>(*ground)) {
                    return {UseResult::REFUSED, {at}};
                }
            }

            Placement how{.face = use.face, .upperHalf = use.upperHalf, .yaw = use.yaw};
            if (block && types.has<world::Torch>(*block)) {
                const auto face = torchFace(blocks, at, overGrass ? 1 : use.face);
                if (!face) {
                    return {UseResult::REFUSED, {at}};
                }
                how.face = *face;
            }
            auto state = placedState(types, placed, how);
            const auto* old = types.find(blocks.getBlock(at.x, at.y, at.z));
            const auto* powder = block ? types.get<world::Hardens>(*block) : nullptr;
            if (powder && old && types.has<world::Liquid>(*old)) {
                state = types.find(powder->into)->hash;  // поставили просто у воду
            }
            const auto* future = types.find(state);
            const auto box = future ? boxOf(types, *future) : entity::Box{};

            const bool isFrame = block && types.has<world::Displays>(*block);
            // рамка тонка, гравцеві не заважає, зате їй потрібна стіна
            const bool fits = isFrame ? canHang(blocks, at, use.face)
                                      : (block && !block->solid) ||
                                                !entity::isOccupied(world.registry(), at.x, at.y, at.z, box);
            const bool isFree = attached && isReplaceable(blocks, at.x, at.y, at.z) && fits;
            if (!isFree || !blocks.setBlock(at.x, at.y, at.z, state)) {
                return {UseResult::REFUSED, {at}};
            }
            updateStairs(blocks, at);
            updateFences(blocks, at);
            if (!use.sneaking) {  // навпочіпки скрині лишаються окремими
                joinChest(blocks, at);
            }
            return {UseResult::ITEM_SPENT};
        }
    }  // namespace

    UseOutcome useBlock(World& world, const BlockUse& use) {
        for (const auto rule : {openBlock, useBed, useFrame, workWithTool, plantSeeds, useBucket, useIgniter}) {
            if (auto outcome = rule(world, use)) {
                return *std::move(outcome);
            }
        }
        return placeBlock(world, use);
    }
}  // namespace gc::game
