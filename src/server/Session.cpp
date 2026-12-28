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
            for (const auto &item: world::items().all()) {
                items.push_back({
                    .id = item.id,
                    .block = world::items().blockOf(item.id),
                    .category = static_cast<std::uint8_t>(item.category)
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
                .damage = stack.damage
            };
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

    void Session::setPlayer(const game::PlayerData &player) {
        spawn_ = player.position;
        look_ = {.pitch = player.pitch, .yaw = player.yaw, .headYaw = player.yaw};
        inventory_ = player.inventory;
        mode_ = player.mode;
        health_ = player.health;
        hunger_ = player.hunger;
    }

    game::PlayerData Session::player() const {
        // хто вийшов з екрана смерті, наступного разу з'явиться на спавні
        return {
            .position = isDead() ? game::SPAWN : position_.value_or(spawn_),
            .pitch = look_.pitch,
            .yaw = look_.yaw,
            .inventory = inventory_,
            .mode = mode_,
            .health = isDead() ? game::MAX_HEALTH : health_,
            .hunger = isDead() ? game::Hunger{} : hunger_
        };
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

    void Session::hurt(int damage) {
        health_ = std::max(health_ - damage, 0);
        sendHealth();
    }

    void Session::heal(int amount) {
        if (health_ < game::MAX_HEALTH) {
            health_ = std::min(health_ + amount, game::MAX_HEALTH);
            sendHealth();
        }
    }

    void Session::tire(float points) {
        if (isCreative()) {
            return;
        }
        const int before = hunger_.food;
        hunger_.tire(points);
        if (hunger_.food != before) {
            sendHealth();
        }
    }

    void Session::useItem() {
        constexpr std::uint64_t EATING = 32; // стільки тіків їдять
        constexpr std::uint64_t EARLY = 4; // пакети приходять нерівно
        constexpr std::uint64_t LATE = 20;

        const auto *food = world::items().foodOf(held().id);
        if (!food || isCreative() || hunger_.isFull()) {
            eatingSince_.reset();
            return;
        }
        const auto chewed = eatingSince_ ? ticks_ - *eatingSince_ : 0;
        if (eatingSince_ && chewed < EATING - EARLY) {
            return; // ще жує
        }
        // клієнт шле той самий пакет і на початку, і коли доїв
        if (eatingSince_ && chewed <= EATING + LATE) {
            consume(heldSlot_);
            hunger_.eat(*food);
            sendHealth();
            sendInventory();
        }
        eatingSince_ = ticks_; // тримає кнопку далі: їсть наступний
    }

    void Session::respawn(const protocol::Vec3 &feet) {
        health_ = game::MAX_HEALTH;
        hunger_ = {};
        eatingSince_.reset();
        setPosition(feet);
        staleMoves_ = 40; // дві секунди руху
        inventoryOpen_ = false; // екран смерті закрив його сам
        container_.reset();
        sendHealth();
        sendPacket(protocol::SetPlayerFlagsPacket{});
        sendPacket(protocol::UpdateMovementPacket{});
        sendPacket(protocol::MovePlayerPacket{feet, look_.pitch, look_.yaw, look_.headYaw});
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
            slots.push_back(shown(inventory_.at(slot)));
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
        sendPacket(protocol::SetPlayerGameTypePacket{static_cast<int>(mode_)});
        sendPacket(protocol::UpdateAbilitiesPacket{isCreative()});
    }

    void Session::sendHealth() {
        sendPacket(protocol::UpdateHealthPacket{health_, hunger_.food});
    }

    void Session::sendGrid() {
        constexpr std::uint32_t FIRST = 28; // так ці слоти нумерує клієнт
        for (std::uint32_t i = 0; i < game::Inventory::GRID_SLOTS; ++i) {
            const auto &stack = inventory_.at(game::Inventory::GRID + static_cast<int>(i));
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
                        const float pitch = packet.f32();
                        const float yaw = packet.f32();
                        auto p = packet.vec3();
                        if (std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z)) {
                            p.y -= protocol::EYE_HEIGHT;
                            acceptPosition(p);
                        }
                        packet.f32(); // move vector x
                        packet.f32(); // move vector z
                        const float headYaw = packet.f32();
                        if (std::isfinite(pitch) && std::isfinite(yaw) && std::isfinite(headYaw)) {
                            look_ = {.pitch = pitch, .yaw = yaw, .headYaw = headYaw};
                        }
                        handleInputActions(packet);
                    }
                    break;
                case TEXT:
                    if (state_ == State::IN_GAME) {
                        packet.boolean(); // localize
                        packet.u8(); // категорія
                        if (packet.u8() != protocol::TextPacket::CHAT) {
                            break;
                        }
                        packet.string(); // ім'я від клієнта: не довіряємо, ігноруємо
                        auto message = packet.string();
                        // прибираємо керуючі символи (UTF-8 не зачіпається)
                        std::erase_if(message, [](unsigned char c) { return c < 32 || c == 127; });
                        if (!message.empty() && message.size() <= 512 && chat_.size() < 4) {
                            chat_.push_back(std::move(message));
                        }
                    }
                    break;
                case PLAYER_ACTION:
                    if (state_ == State::IN_GAME) {
                        constexpr int RESPAWN_ACTION = 7;
                        constexpr int CREATIVE_DESTROY = 13;
                        packet.varuint(); // runtime id
                        const auto action = packet.varint();
                        const int x = static_cast<int>(packet.varint());
                        const int y = static_cast<int>(packet.varint());
                        const int z = static_cast<int>(packet.varint());
                        spdlog::info("дія {} над блоком {} {} {}", action, x, y, z);
                        if (action == RESPAWN_ACTION && isDead()) {
                            respawnRequested_ = true;
                        }
                        if (action == CREATIVE_DESTROY && canAct() && isCreative() && breaks_.size() < 64) {
                            breaks_.push_back({.x = x, .y = y, .z = z});
                        }
                    }
                    break;
                case INVENTORY_TRANSACTION:
                    if (canAct()) {
                        protocol::InventoryTransactionPacket transaction;
                        transaction.read(packet);
                        if (const auto &click = transaction.click(); click && clicks_.size() < 64) {
                            clicks_.push_back(*click);
                        }
                        if (const auto &thrown = transaction.thrown()) {
                            if (thrown->slot < game::Inventory::SLOTS) {
                                inventory_.drop(thrown->slot, thrown->count);
                            }
                            sendInventory(); // показуємо, що лишилося насправді
                        }
                        if (transaction.usedItem()) {
                            useItem();
                        }
                        if (transaction.releasedItem()) {
                            eatingSince_.reset();
                        }
                    }
                    break;

                case MOB_EQUIPMENT:
                    if (isInGame()) {
                        protocol::MobEquipmentPacket equipment;
                        equipment.read(packet);
                        if (equipment.isInventory() && equipment.slot() < game::Inventory::HOTBAR) {
                            if (heldSlot_ != equipment.slot()) {
                                eatingSince_.reset(); // узяв інше, не доївши
                            }
                            heldSlot_ = equipment.slot();
                        }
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
                    if (isInGame() && isDead()) {
                        packet.vec3(); // клієнт не вирішує, де з'явитися
                        if (packet.u8() == protocol::RespawnPacket::CLIENT_READY) {
                            respawnRequested_ = true;
                        }
                    }
                    break;
                case COMMAND_REQUEST:
                    if (state_ == State::IN_GAME) {
                        handleCommand(packet.string());
                    }
                    break;
                case PACKET_VIOLATION_WARNING: {
                    const auto type = packet.varint();
                    const auto severity = packet.varint();
                    const auto badId = packet.varint();
                    const auto context = packet.string();
                    spdlog::error("клієнт скаржиться: пакет {}, тип {}, рівень {}: {}", badId, type, severity, context);
                    break;
                }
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
            sendPacket(protocol::StartGamePacket{spawn_, look_.pitch, look_.yaw, static_cast<int>(mode_), GAME_RULES});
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

    void Session::handleInputActions(protocol::BinaryReader &reader) {
        protocol::InputActions actions;
        actions.read(reader);
        sneaking_ = actions.sneaking;
        sprinting_ = actions.sprinting;
        if (actions.jumped) {
            tire(sprinting_ ? 0.2f : 0.05f);
        }
        for (const auto &action: actions.blocks) {
            if (blockActions_.size() < 64) {
                blockActions_.push_back(action);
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

        if (sprinting_ && position_) {
            const float distance = std::hypot(feet.x - position_->x, feet.z - position_->z);
            tire(std::min(distance, 2.f) * 0.1f); // за один пакет далі двох блоків не пробіжиш
        }
        staleMoves_ = 0;
        position_ = feet;
        if (moves_.size() < 64) {
            moves_.push_back(feet);
        }
    }

    void Session::handleStackRequests(std::span<const protocol::StackRequest> requests) {
        bool rejected = false;
        const auto slots = containerSlots();
        for (const auto &request: requests) {
            const auto response = applyRequest(inventory_, request, isCreative(), slots);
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

    void Session::openContainer(world::WindowType type, world::BlockStorage &blocks, const game::ContainerBlocks &container) {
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

    std::vector<world::ItemStack *> Session::containerSlots() {
        std::vector<world::ItemStack *> slots;
        // false, якщо цю половину вже зламали
        const auto add = [&](BlockPos at) {
            auto *entity = blocks_->editEntity(at.x, at.y, at.z);
            if (!entity) {
                return false;
            }
            for (auto &stack: world::slotsOf(*entity)) {
                slots.push_back(&stack);
            }
            return true;
        };
        if (!container_ || !add(container_->left) || (container_->right && !add(*container_->right))) {
            return {};
        }
        return slots;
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
        const auto *entity = container_ ? blocks_->entity(container_->left.x, container_->left.y, container_->left.z) : nullptr;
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
        if (inventory_.returnItems()) {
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
        if (window == 0 || window == window_ || window == NONE) { // інакше це запізніла відповідь про старе вікно
            forgetWindow();
        }
    }

    // поки дві команди; справжнє дерево команд буде окремо
    void Session::handleCommand(std::string_view line) {
        if (line == "/os") {
            statusRequested_ = true; // відповість Server: він знає про світ і тіки
            return;
        }
        constexpr std::string_view GAMEMODE = "/gamemode ";
        const auto mode = line.starts_with(GAMEMODE) ? game::parseGameMode(line.substr(GAMEMODE.size())) : std::nullopt;
        if (!mode) {
            sendPacket(protocol::SystemTextPacket{"§cЄ лише /gamemode survival, /gamemode creative та /os"});
            return;
        }
        mode_ = *mode;
        sendGameMode();
        sendInventory();
        sendPacket(protocol::SystemTextPacket{isCreative() ? "Режим: творчість" : "Режим: виживання"});
    }
} // namespace gc::server
