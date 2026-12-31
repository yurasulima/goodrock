#include "Session.hpp"

#include <spdlog/spdlog.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <exception>
#include <iterator>
#include <ranges>
#include <stdexcept>
#include <tracy/Tracy.hpp>
#include <utility>
#include <variant>

#include "StackRequests.hpp"
#include "protocol/Constants.hpp"
#include "protocol/packets/ChunkRadiusUpdatedPacket.hpp"
#include "protocol/packets/ContainerDataPacket.hpp"
#include "protocol/packets/ContainerPackets.hpp"
#include "protocol/packets/CraftingDataPacket.hpp"
#include "protocol/packets/CreativeContentPacket.hpp"
#include "protocol/packets/DisconnectPacket.hpp"
#include "protocol/packets/GameModePackets.hpp"
#include "protocol/packets/HealthPackets.hpp"
#include "protocol/packets/InventoryContentPacket.hpp"
#include "protocol/packets/InventorySlotPacket.hpp"
#include "protocol/packets/ItemRegistryPacket.hpp"
#include "protocol/packets/ItemStackRequestPacket.hpp"
#include "protocol/packets/ItemStackResponsePacket.hpp"
#include "protocol/packets/JigsawStructureDataPacket.hpp"
#include "protocol/packets/LevelChunkPacket.hpp"
#include "protocol/packets/MobEquipmentPacket.hpp"
#include "protocol/packets/MovePlayerPacket.hpp"
#include "protocol/packets/NetworkChunkPublisherUpdatePacket.hpp"
#include "protocol/packets/PlayStatusPacket.hpp"
#include "protocol/packets/PlayerStatePackets.hpp"
#include "protocol/packets/RequestChunkRadiusPacket.hpp"
#include "protocol/packets/ResourcePackClientResponsePacket.hpp"
#include "protocol/packets/ResourcePackStackPacket.hpp"
#include "protocol/packets/ResourcePacksInfoPacket.hpp"
#include "protocol/packets/StartGamePacket.hpp"
#include "protocol/packets/TextPacket.hpp"
#include "protocol/packets/VoxelShapesPacket.hpp"
#include "world/Chunk.hpp"
#include "world/item/Items.hpp"
#include "world/item/Recipes.hpp"

namespace gc::server {
    namespace {
        constexpr std::array GAME_RULES{
            protocol::GameRule{.name = "playerWaypoints", .value = 1u}, // 1: видно всіх, 0: вимкнено
            protocol::GameRule{.name = "showCoordinates", .value = true}, // координати вгорі зліва
        };

        // rest: усе, що написали після /os
        std::optional<StatusPage> parseStatusPage(std::string_view rest) {
            if (rest.empty()) {
                return StatusPage::SUMMARY;
            }
            if (rest == " ram") {
                return StatusPage::MEMORY;
            }
            if (rest == " chunks") {
                return StatusPage::CHUNKS;
            }
            if (rest == " threads") {
                return StatusPage::THREADS;
            }
            return std::nullopt;
        }

        // Радіус у блоках, у якому клієнт тримає чанки. Два зайві чанки запасу, бо він міряє
        // від самого гравця, а сервер від чанка: інакше на межі клієнт викидав би те, що ми вважаємо надісланим
        std::uint32_t visibleBlocks(std::int32_t radius) {
            return static_cast<std::uint32_t>((radius + 2) * world::Chunk::SIZE);
        }

        std::vector<protocol::ItemEntry> itemEntries() {
            std::vector<protocol::ItemEntry> entries;
            for (const auto &item: world::items().all()) {
                const auto *seeds = world::items().get<world::Plants>(item);
                const auto *food = world::items().get<world::Food>(item);
                entries.push_back({
                    .name = item.name,
                    .id = item.id,
                    .crop = seeds ? seeds->crop : "",
                    .nutrition = food ? food->nutrition : 0,
                    .saturation = food ? food->saturation : 0.f
                });
            }
            return entries;
        }

        std::vector<protocol::CreativeItem> creativeItems() {
            std::vector<protocol::CreativeItem> items;
            for (const auto *item: world::creativeMenu()) {
                items.push_back({
                    .id = item->id,
                    .block = world::items().blockOf(item->id),
                    .category = static_cast<std::uint8_t>(item->category)
                });
            }
            return items;
        }

        std::vector<protocol::RecipeEntry> recipeEntries() {
            std::vector<protocol::RecipeEntry> entries;
            for (const auto &recipe: world::recipes().all()) {
                protocol::RecipeEntry entry{
                    .width = recipe.width,
                    .height = recipe.height,
                    .output = recipe.output,
                    .count = static_cast<std::uint16_t>(recipe.count),
                    .block = world::items().blockOf(recipe.output),
                    .station = recipe.station == world::Station::FURNACE ? "furnace" : "crafting_table"
                };
                for (const auto &ingredient: recipe.input) {
                    entry.input.push_back({.name = ingredient.name, .isTag = ingredient.isTag});
                }
                entries.push_back(std::move(entry));
            }
            return entries;
        }

        protocol::ItemStack shown(const game::ItemStack &stack) {
            return {
                .id = stack.id,
                .stackId = stack.stackId,
                .count = stack.count,
                .block = world::items().blockOf(stack.id),
                .damage = stack.damage,
                .map = stack.map
            };
        }


        // Слоти відкритого блока підряд; порожньо, якщо нічого не відкрито або половину скрині вже зламали.
        // find(at) дістає дані блока: лише для читання або для зміни
        template<class Stack, class Find>
        std::vector<Stack *> slotsOf(const std::optional<game::ContainerBlocks> &container, Find find) {
            std::vector<Stack *> slots;
            const auto add = [&](const BlockPos &at) {
                auto *entity = find(at);
                if (!entity) {
                    return false;
                }
                for (auto &stack: world::slotsOf(*entity)) {
                    slots.push_back(&stack);
                }
                return true;
            };
            if (!container || !add(container->left) || (container->right && !add(*container->right))) {
                return {};
            }
            return slots;
        }

        template<class Stack, class Slots>
std::vector<Stack *> pointersTo(Slots &slots) {
            std::vector<Stack *> pointers;
            for (auto &stack: slots) {
                pointers.push_back(&stack);
            }
            return pointers;
        }

    } // namespace

    void Session::push(std::vector<std::byte> batch) {
        ZoneScoped;
        if (closed_) {
            return; // цю чергу вже ніхто не читатиме
        }
        const auto plain = protocol::decompress(batch);
        if (!plain) {
            spdlog::warn("не вдалося розпакувати батч");
            return;
        }

        std::vector<RawPacket> parsed;
        protocol::BinaryReader reader{{reinterpret_cast<const std::uint8_t *>(plain->data()), plain->size()}};
        try {
            while (reader.remaining() > 0) {
                protocol::BinaryReader packet{reader.bytes(reader.varuint())};
                const auto id = static_cast<protocol::PacketId>(packet.varuint() & 0x3ff);
                const auto body = packet.bytes(packet.remaining());
                parsed.push_back({.id = id, .body = {body.begin(), body.end()}});
            }
        } catch (const std::out_of_range &e) {
            spdlog::warn("битий пакет: {}", e.what());
        }

        std::lock_guard lock{mutex_};
        std::ranges::move(parsed, std::back_inserter(incoming_));
    }

    void Session::setSender(Sender sender) {
        std::lock_guard lock{mutex_};
        sender_ = std::move(sender);
    }

    void Session::flush() {
        for (auto &queued: queued_) {
            for (const auto &message: queued.before.take()) {
                send(message);
            }
            for (const auto &message: *queued.cached) {
                send(message);
            }
        }
        queued_.clear();

        for (const auto &message: outgoing_.take()) {
            send(message);
        }
    }

    void Session::kick(int reason, std::string_view message) {
        sendPacket(protocol::DisconnectPacket{reason, message});
        flush(); // надсилаємо зараз: наступного тіка в цієї сесії вже не буде
        close();
    }

    void Session::setPlayer(const game::PlayerData &data) {
        spawn_ = data.position;
        player_ = game::Player{data};
    }

    game::PlayerData Session::savedPlayer() const {
        auto data = player_.data();
        if (!player_.isDead()) { // хто вийшов з екрана смерті, наступного разу з'явиться на спавні
            data.position = position_.value_or(spawn_);
        }
        return data;
    }

    void Session::tick(ChunkCache &cache) {
        cache_ = &cache;
        ++ticks_;
        std::vector<RawPacket> packets;
        {
            std::lock_guard lock{mutex_};
            packets.swap(incoming_);
        }

        for (const auto &packet: packets) {
            handlePacket(packet);
        }
    }

    void Session::respawn(const protocol::Vec3 &feet) {
        player_.revive();
        setPosition(feet);
        staleMoves_ = 40; // дві секунди руху
        inventoryOpen_ = false; // екран смерті закрив його сам
        container_.reset();
        sendHealth();
        sendPacket(protocol::SetPlayerFlagsPacket{});
        sendPacket(protocol::UpdateMovementPacket{});
        const auto &look = player_.look();
        sendPacket(protocol::MovePlayerPacket{feet, look.pitch, look.yaw, look.headYaw});
        sendPacket(protocol::RespawnPacket{feet});
        sendInventory();
    }

    void Session::sendPacket(const protocol::OutboundPacket &packet) {
        ZoneScoped;
        thread_local protocol::BinaryWriter writer; // один на потік, щоб не виділяти пам'ять на кожен пакет
        writer.clear();
        packet.write(writer);
        outgoing_.add(std::to_underlying(packet.id()), writer.data());
    }

    void Session::sendSpawn() {
        spawned_ = true;
        sendChunks(std::min(sentRadius_, protocol::CHUNK_RADIUS));
        sendPacket(protocol::SetPlayerFlagsPacket{});
        sendPacket(protocol::UpdateMovementPacket{});
        sendHealth();
        sendGameMode();
        sendPacket(protocol::PlayStatusPacket{protocol::PlayStatusPacket::Status::PLAYER_SPAWN});
        sendPacket(protocol::CreativeContentPacket{creativeItems()});
        sendInventory();
        sendPacket(protocol::CraftingDataPacket{recipeEntries()});
    }

    void Session::sendCenter(int x, int y, int z) {
        sendPacket(protocol::NetworkChunkPublisherUpdatePacket{
            x, y, z, visibleBlocks(sentRadius_)
        });
    }

    void Session::sendChunk(int cx, int cz) {
        const auto data = cache_->payload(cx, cz);
        sendPacket(protocol::LevelChunkPacket{cx, cz, data});
    }

    void Session::sendInventory() {
        std::vector<protocol::ItemStack> slots;
        for (int slot = 0; slot < game::Inventory::SLOTS; ++slot) {
            slots.push_back(shown(player_.inventory().at(slot)));
        }
        sendPacket(protocol::InventoryContentPacket{std::move(slots)});
    }

    void Session::send(const std::vector<std::byte> &data) {
        ZoneScoped;
        Sender sender;
        {
            std::lock_guard lock{mutex_};
            sender = sender_; // копія під замком
        }

        if (!sender) {
            return;
        }
        try {
            sender(data);
        } catch (const std::exception &e) {
            spdlog::warn("не вдалося надіслати: {}", e.what());
        }
    }

    // лише при вході: далі чанки шле Server
    void Session::sendChunks(std::int32_t radius) {
        ZoneScoped;
        const int x = static_cast<int>(std::floor(spawn_.x));
        const int z = static_cast<int>(std::floor(spawn_.z));
        sendPacket(protocol::NetworkChunkPublisherUpdatePacket{
            x, static_cast<int>(std::floor(spawn_.y)), z, visibleBlocks(radius)
        });

        const int cx = x >> 4; // ділення на 16 з округленням униз
        const int cz = z >> 4;
        if (cx == 0 && cz == 0) {
            queued_.push_back({std::exchange(outgoing_, {}), &cache_->get(radius)}); // готові стиснуті байти
            return;
        }
        for (int dx = -radius; dx <= radius; ++dx) {
            for (int dz = -radius; dz <= radius; ++dz) {
                sendChunk(cx + dx, cz + dz);
            }
        }
    }

    void Session::sendGameMode() {
        sendPacket(protocol::SetPlayerGameTypePacket{static_cast<int>(player_.mode())});
        sendPacket(protocol::UpdateAbilitiesPacket{player_.isCreative()});
    }

    void Session::sendHealth() {
        shownHealth_ = player_.health();
        shownFood_ = player_.hunger().food;
        sendPacket(protocol::UpdateHealthPacket{shownHealth_, shownFood_});
    }

    void Session::showHealth() {
        if (player_.health() != shownHealth_ || player_.hunger().food != shownFood_) {
            sendHealth();
        }
    }

    void Session::sendGrid() {
        constexpr std::uint32_t FIRST = 28; // так ці слоти нумерує клієнт
        for (std::uint32_t i = 0; i < game::Inventory::GRID_SLOTS; ++i) {
            const auto &stack = player_.inventory().at(game::Inventory::GRID + static_cast<int>(i));
            sendPacket(protocol::InventorySlotPacket{protocol::InventorySlotPacket::UI, FIRST + i, shown(stack)});
        }
    }

    void Session::handlePacket(const RawPacket &raw) {
        ZoneScoped;
        protocol::BinaryReader packet{raw.body};
        using enum protocol::PacketId;

        if (raw.id != PLAYER_AUTH_INPUT) {
            spdlog::debug("пакет id={}, тіло {} байт", std::to_underlying(raw.id), packet.remaining());
        }

        try {
            switch (raw.id) {
                case LOGIN:
                    if (state_ == State::LOGIN) {
                        handleLogin();
                    }
                    break;
                case RESOURCE_PACK_CLIENT_RESPONSE:
                    if (state_ == State::RESOURCE_PACKS) {
                        handleResourcePackResponse(packet);
                    }
                    break;
                case REQUEST_CHUNK_RADIUS:
                    if (state_ == State::SPAWNING || state_ == State::IN_GAME) {
                        handleChunkRadiusRequest(packet);
                    }
                    break;
                case SET_LOCAL_PLAYER_AS_INITIALIZED:
                    if (state_ == State::SPAWNING) {
                        state_ = State::IN_GAME;
                        spdlog::info("гравець заспавнився");
                    }
                    break;
                case PLAYER_AUTH_INPUT:
                    if (canAct()) {
                        handlePlayerInput(packet);
                    }
                    break;
                case TEXT:
                    if (isInGame()) {
                        handleText(packet);
                    }
                    break;
                case PLAYER_ACTION:
                    if (isInGame()) {
                        handlePlayerAction(packet);
                    }
                    break;
                case INVENTORY_TRANSACTION:
                    if (canAct()) {
                        handleInventoryTransaction(packet);
                    }
                    break;
                case MOB_EQUIPMENT:
                    if (isInGame()) {
                        handleMobEquipment(packet);
                    }
                    break;
                case INTERACT:
                    if (canAct()) {
                        handleInteract(packet);
                    }
                    break;
                case CONTAINER_CLOSE:
                    if (state_ == State::IN_GAME) {
                        handleContainerClose(packet);
                    }
                    break;
                case ITEM_STACK_REQUEST:
                    if (canAct()) {
                        protocol::ItemStackRequestPacket request;
                        request.read(packet);
                        handleStackRequests(request.requests());
                    }
                    break;
                case RESPAWN:
                    if (isInGame() && player_.isDead()) {
                        handleRespawn(packet);
                    }
                    break;
                case MAP_INFO_REQUEST:
                    // інвентар клієнт отримує ще до появи у світі, тоді ж і питає про мапи, причому лише раз
                    if ((state_ == State::SPAWNING || isInGame()) && mapRequests_.size() < 64) {
                        mapRequests_.push_back(packet.varint()); // далі точки від клієнта: вони нам не потрібні
                    }
                    break;
                case COMMAND_REQUEST:
                    if (state_ == State::IN_GAME) {
                        handleCommand(packet.string());
                    }
                    break;
                case PACKET_VIOLATION_WARNING:
                    handleViolationWarning(packet);
                    break;
                default:
                    break;
            }
        } catch (const std::out_of_range &e) {
            spdlog::warn("битий пакет: {}", e.what());
        }
    }

    void Session::handleLogin() {
        using Status = protocol::PlayStatusPacket::Status;
        // ім'я та номер акаунта вже перевірені в Signaling, самому пакету не довіряємо

        if (refused_) {
            spdlog::info("{} не зайшов: сервер заповнений", identity_.name);
            kick(protocol::DisconnectPacket::SERVER_FULL, "Сервер заповнений");
            return;
        }
        spdlog::info("заходить {}", identity_.name);
        sendPacket(protocol::PlayStatusPacket{Status::LOGIN_SUCCESS});
        sendPacket(protocol::ResourcePacksInfoPacket{});
        state_ = State::RESOURCE_PACKS;
    }

    void Session::handleResourcePackResponse(protocol::BinaryReader &reader) {
        using Status = protocol::ResourcePackClientResponsePacket::Status;

        protocol::ResourcePackClientResponsePacket response;
        response.read(reader);
        spdlog::info("відповідь про ресурси: {}", std::to_underlying(response.status()));

        if (response.status() == Status::SEND_PACKS) {
            sendPacket(protocol::ResourcePackStackPacket{});
        } else if (response.status() == Status::COMPLETED) {
            sendPacket(protocol::JigsawStructureDataPacket{});
            sendPacket(protocol::VoxelShapesPacket{});
            sendPacket(protocol::StartGamePacket{
                spawn_, player_.look().pitch, player_.look().yaw, static_cast<int>(player_.mode()), worldTime_,
                GAME_RULES
            });
            sendPacket(protocol::ItemRegistryPacket{itemEntries()});
            state_ = State::SPAWNING;
        }
    }

    void Session::handleChunkRadiusRequest(protocol::BinaryReader &reader) {
        protocol::RequestChunkRadiusPacket request;
        request.read(reader);
        spdlog::info("клієнт просить радіус {}", request.radius());

        const auto radius = std::clamp(request.radius(), 1, protocol::MAX_VIEW_RADIUS);
        sendPacket(protocol::ChunkRadiusUpdatedPacket{radius});

        sentRadius_ = radius; // самі чанки дошле Server
    }

    void Session::handlePlayerInput(protocol::BinaryReader &reader) {
        const float pitch = reader.f32();
        const float yaw = reader.f32();
        const auto eyes = reader.vec3();
        if (std::isfinite(eyes.x) && std::isfinite(eyes.y) && std::isfinite(eyes.z)) {
            acceptPosition({.x = eyes.x, .y = eyes.y - protocol::EYE_HEIGHT, .z = eyes.z});
        }
        reader.f32(); // move vector x
        reader.f32(); // move vector z
        const float headYaw = reader.f32();
        if (std::isfinite(pitch) && std::isfinite(yaw) && std::isfinite(headYaw)) {
            player_.setLook({.pitch = pitch, .yaw = yaw, .headYaw = headYaw});
        }
        handleInputActions(reader);
    }

    void Session::handleText(protocol::BinaryReader &reader) {
        reader.boolean(); // localize
        reader.u8(); // категорія
        if (reader.u8() != protocol::TextPacket::CHAT) {
            return;
        }
        reader.string(); // ім'я від клієнта: не довіряємо, ігноруємо
        auto message = reader.string();
        // прибираємо керуючі символи (UTF-8 не зачіпається)
        std::erase_if(message, [](unsigned char c) { return c < 32 || c == 127; });
        if (!message.empty() && message.size() <= 512 && chat_.size() < 4) {
            chat_.push_back(std::move(message));
        }
    }

    void Session::handlePlayerAction(protocol::BinaryReader &reader) {
        constexpr int RESPAWN = 7;
        reader.varuint(); // runtime id
        const auto action = reader.varint();
        const int x = static_cast<int>(reader.varint());
        const int y = static_cast<int>(reader.varint());
        const int z = static_cast<int>(reader.varint());
        spdlog::info("дія {} над блоком {} {} {}", action, x, y, z);
        if (action == RESPAWN && player_.isDead()) {
            respawnRequested_ = true;
        }
    }

    void Session::handleInventoryTransaction(protocol::BinaryReader &reader) {
        protocol::InventoryTransactionPacket transaction;
        transaction.read(reader);
        if (const auto &click = transaction.click(); click && clicks_.size() < 64) {
            clicks_.push_back(*click);
        }

        if (const auto &attacked = transaction.attacked(); attacked && attacks_.size() < 64) {
            attacks_.push_back(*attacked);
        }

        if (const auto &thrown = transaction.thrown()) {
            if (thrown->slot < game::Inventory::SLOTS) {
                player_.inventory().drop(thrown->slot, thrown->count);
            }
            sendInventory(); // показуємо, що лишилося насправді
        }
        if (transaction.usedItem() && player_.eatHeld(ticks_)) {
            sendInventory();
        }
        if (transaction.usedItem() && !transaction.repeated() && canAct()) {
            clickedAir_ = true;
        }
        if (transaction.releasedItem()) {
            player_.stopEating();
        }
    }

    void Session::handleMobEquipment(protocol::BinaryReader &reader) {
        protocol::MobEquipmentPacket equipment;
        equipment.read(reader);
        if (equipment.isInventory() && equipment.slot() < game::Inventory::HOTBAR) {
            player_.hold(equipment.slot());
        }
    }

    void Session::handleRespawn(protocol::BinaryReader &reader) {
        reader.vec3(); // клієнт не вирішує, де з'явитися
        if (reader.u8() == protocol::RespawnPacket::CLIENT_READY) {
            respawnRequested_ = true;
        }
    }

    void Session::handleViolationWarning(protocol::BinaryReader &reader) {
        const auto type = reader.varint();
        const auto severity = reader.varint();
        const auto badId = reader.varint();
        const auto context = reader.string();
        spdlog::error("клієнт скаржиться: пакет {}, тип {}, рівень {}: {}", badId, type, severity, context);
    }

    void Session::handleInputActions(protocol::BinaryReader &reader) {
        protocol::InputActions actions;
        actions.read(reader);
        player_.setSneaking(actions.sneaking);
        player_.setSprinting(actions.sprinting);
        if (actions.jumped) {
            player_.tire(player_.isSprinting() ? 0.2f : 0.05f);
        }
        for (const auto &action: actions.blocks) {
            if (blockActions_.size() < 64) {
                blockActions_.push_back(action);
            }
            // у творчості блок ламається одразу; про це пише кожен клієнт, і Windows, і Android
            const bool broken = action.action == protocol::BlockAction::DESTROY && player_.isCreative();
            if (broken && breaks_.size() < 64) {
                breaks_.push_back({.x = action.x, .y = action.y, .z = action.z});
            }
        }
        if (actions.request) {
            handleStackRequests({&*actions.request, 1});
        }
    }

    void Session::acceptPosition(const protocol::Vec3 &feet) {
        if (staleMoves_ > 0 && std::hypot(feet.x - position_->x, feet.y - position_->y, feet.z - position_->z) > 3.f) {
            staleMoves_ -= 1; // клієнт ще не отримав телепорт
            return;
        }

        if (player_.isSprinting() && position_) {
            const float distance = std::hypot(feet.x - position_->x, feet.z - position_->z);
            player_.tire(std::min(distance, 2.f) * 0.1f); // за один пакет далі двох блоків не пробіжиш
        }
        staleMoves_ = 0;
        position_ = feet;
        if (moves_.size() < 64) {
            moves_.push_back(feet);
        }
    }

    void Session::handleStackRequests(std::span<const protocol::StackRequest> requests) {
        bool rejected = false;
        const auto slots = editContainerSlots();
        for (const auto &request: requests) {
            const auto response = applyRequest(player_.inventory(), request, player_.isCreative(), slots);
            rejected |= !response.ok;
            for (const auto &[container, changed]: response.changed) {
                if (!isStorage(container)) {
                    continue;
                }
                for (const auto slot: changed | std::views::keys) {
                    containerChanges_.push_back({*container_, slot});
                    rememberSlot(slot, *slots[slot]); // про це клієнт дізнається з відповіді
                }
            }
            sendPacket(protocol::ItemStackResponsePacket{response});
        }
        if (rejected) {
            sendInventory(); // клієнт помилився: показуємо, як є насправді
            sendGrid();
            sendContainer();
        }
    }

    void Session::handleInteract(protocol::BinaryReader &reader) {
        constexpr int OPEN_INVENTORY = 6;
        // другий такий пакет поспіль може зламати клієнт, тому пам'ятаємо, що вже відкрито
        if (reader.u8() != OPEN_INVENTORY || inventoryOpen_) {
            return;
        }
        inventoryOpen_ = true;
        const auto p = position_.value_or(protocol::Vec3{});
        sendPacket(protocol::ContainerOpenPacket{
            0, protocol::ContainerOpenPacket::INVENTORY,
            static_cast<int>(std::floor(p.x)), static_cast<int>(std::floor(p.y)),
            static_cast<int>(std::floor(p.z))
        });
    }

    void Session::openWindow(world::WindowType type, int x, int y, int z) {
        if (inventoryOpen_) {
            return;
        }
        inventoryOpen_ = true;
        windowType_ = type;
        window_ = static_cast<std::uint8_t>(window_ % 99 + 1); // від 1 до 99, бо 0 це інвентар
        sendPacket(protocol::ContainerOpenPacket{window_, std::to_underlying(type), x, y, z});
    }

    void Session::openContainer(world::WindowType type, world::BlockStorage &blocks,
                                const game::ContainerBlocks &container) {
        if (inventoryOpen_) {
            return;
        }
        openWindow(type, container.left.x, container.left.y, container.left.z);
        blocks_ = &blocks;
        container_ = container;
        shownFurnace_ = {}; // у нового вікна вогонь і стрілка на нулі
        sendContainer();
    }

    void Session::closeContainer() {
        sendPacket(protocol::ContainerClosePacket{window_, std::to_underlying(windowType_), true});
        forgetWindow();
    }

    std::vector<const world::ItemStack *> Session::containerSlots() const {
        if (container_ && game::isEnderChest(*blocks_, container_->left)) {
            return pointersTo<const world::ItemStack>(player_.enderChest());
        }
        return slotsOf<const world::ItemStack>(container_, [this](const BlockPos &at) {
            return std::as_const(*blocks_).entity(at.x, at.y, at.z);
        });
    }

    std::vector<world::ItemStack *> Session::editContainerSlots() {
        if (container_ && game::isEnderChest(*blocks_, container_->left)) {
            return pointersTo<world::ItemStack>(player_.enderChest());
        }
        return slotsOf<world::ItemStack>(container_, [this](const BlockPos &at) {
            return blocks_->editEntity(at.x, at.y, at.z);
        });
    }

    void Session::sendContainer() {
        std::vector<protocol::ItemStack> slots;
        for (const auto *stack: containerSlots()) {
            rememberSlot(static_cast<int>(slots.size()), *stack);
            slots.push_back(shown(*stack));
        }
        if (!slots.empty()) {
            sendPacket(protocol::InventoryContentPacket{std::move(slots), window_});
        }
    }

    void Session::sendContainerSlot(int slot) {
        const auto slots = containerSlots();
        if (static_cast<std::size_t>(slot) < slots.size()) {
            sendPacket(protocol::InventorySlotPacket{window_, static_cast<std::uint32_t>(slot), shown(*slots[slot])});
            rememberSlot(slot, *slots[slot]);
        }
    }

    void Session::rememberSlot(int slot, const world::ItemStack &stack) {
        if (windowType_ == world::WindowType::FURNACE) {
            shownFurnace_.slots.at(static_cast<std::size_t>(slot)) = stack;
        }
    }

    void Session::updateFurnace() {
        const auto *entity = container_
                                 ? blocks_->entity(container_->left.x, container_->left.y, container_->left.z)
                                 : nullptr;
        const auto *furnace = entity ? std::get_if<world::Furnace>(entity) : nullptr;
        if (!furnace) {
            return;
        }
        for (std::size_t slot = 0; slot < furnace->slots.size(); ++slot) {
            if (furnace->slots[slot] != shownFurnace_.slots[slot]) {
                sendContainerSlot(static_cast<int>(slot));
            }
        }
        using Data = protocol::ContainerDataPacket;
        const auto show = [this](Data::Key key, int was, int now) {
            if (now != was) {
                sendPacket(Data{window_, key, now});
            }
        };
        show(Data::Key::COOKED, shownFurnace_.cooked, furnace->cooked);
        show(Data::Key::BURN_LEFT, shownFurnace_.burnLeft, furnace->burnLeft);
        show(Data::Key::BURN_TOTAL, shownFurnace_.burnTotal, furnace->burnTotal);
        shownFurnace_ = *furnace;
    }

    void Session::forgetWindow() {
        inventoryOpen_ = false;
        container_.reset();
        if (player_.inventory().returnItems()) {
            sendInventory();
            sendGrid();
        }
    }

    void Session::handleContainerClose(protocol::BinaryReader &reader) {
        constexpr std::uint8_t NONE = 0xff; // відкрилося одночасно з чатом
        const auto window = reader.u8();
        const auto type = reader.u8();
        if (window != NONE) {
            sendPacket(protocol::ContainerClosePacket{window, type});
        }
        if (window == 0 || window == window_ || window == NONE) {
            // інакше це запізніла відповідь про старе вікно
            forgetWindow();
        }
    }

    // поки дві команди; справжнє дерево команд буде окремо
    void Session::handleCommand(std::string_view line) {
        if (line == "/os" || line.starts_with("/os ")) {
            const auto page = parseStatusPage(line.substr(3));
            if (page) {
                statusRequest_ = page; // відповість Server: він знає про світ і тіки
            } else {
                sendPacket(protocol::SystemTextPacket{"§cПриклади: /os, /os ram, /os chunks, /os threads"});
            }
            return;
        }
        constexpr std::string_view TIME = "/time ";
        if (line.starts_with(TIME)) {
            timeChange_ = game::parseTimeChange(line.substr(TIME.size())); // час один на всіх, тому міняє його Server
            if (!timeChange_) {
                sendPacket(protocol::SystemTextPacket{
                    "§cПриклади: /time set day, /time set night, /time set 6000, /time add 1000"
                });
            }
            return;
        }
        constexpr std::string_view GAMEMODE = "/gamemode ";
        if (!line.starts_with(GAMEMODE)) {
            if (line.starts_with('/') && line.size() <= 512 && commands_.size() < 4) {
                commands_.emplace_back(line.substr(1)); // може, її знає якийсь мод: спитає Server
            }
            return;
        }
        const auto mode = game::parseGameMode(line.substr(GAMEMODE.size()));
        if (!mode) {
            sendPacket(protocol::SystemTextPacket{"§cПриклади: /gamemode survival, /gamemode creative"});
            return;
        }
        player_.setMode(*mode);
        sendGameMode();
        sendInventory();
        sendPacket(protocol::SystemTextPacket{player_.isCreative() ? "Режим: творчість" : "Режим: виживання"});
    }
} // namespace gc::server
