#pragma once

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include "protocol/BatchCodec.hpp"
#include "protocol/Constants.hpp"
#include "protocol/Types.hpp"
#include "protocol/packets/InputActions.hpp"
#include "protocol/packets/Packet.hpp"
#include "server/Server.hpp"

// Фальшивий клієнт для тестів: шле серверу справжні байти й розбирає те, що прийшло у відповідь.
namespace gc::test {
    using protocol::BinaryReader;
    using protocol::BinaryWriter;
    using protocol::BlockAction;
    using protocol::PacketId;

    struct Received {
        PacketId id;
        std::vector<std::uint8_t> body;

        BinaryReader reader() const {
            return BinaryReader{body};
        }
    };

    // збирає фрагменти NetherNet докупи й ділить батч на пакети
    class Inbox {
    public:
        void add(const std::vector<std::byte>& message) {
            const std::scoped_lock lock{mutex_};
            batch_.insert(batch_.end(), message.begin() + 1, message.end());
            if (message.front() != std::byte{0}) {
                return;  // перший байт: скільки фрагментів ще буде
            }
            const auto plain = protocol::decompress(batch_);
            batch_.clear();
            if (!plain) {
                throw std::runtime_error("сервер надіслав зіпсований батч");
            }
            BinaryReader reader{{reinterpret_cast<const std::uint8_t*>(plain->data()), plain->size()}};
            while (reader.remaining() > 0) {
                BinaryReader packet{reader.bytes(reader.varuint())};
                const auto id = static_cast<PacketId>(packet.varuint());
                const auto body = packet.bytes(packet.remaining());
                packets_.push_back({.id = id, .body = {body.begin(), body.end()}});
            }
        }

        std::vector<Received> take() {
            const std::scoped_lock lock{mutex_};
            return std::exchange(packets_, {});
        }

    private:
        std::mutex mutex_;  // сервер може надсилати зі свого потоку
        std::vector<std::byte> batch_;
        std::vector<Received> packets_;
    };

    // блок, який сервер показав клієнту
    struct ShownBlock {
        int x, y, z;
        std::int32_t block;

        bool operator==(const ShownBlock&) const = default;
    };

    class Client {
    public:
        explicit Client(std::string name = "Тест", std::string xuid = "") {
            session->setIdentity({.name = std::move(name), .xuid = std::move(xuid), .uuid = {}});
            session->setSender([inbox = inbox_](const std::vector<std::byte>& message) { inbox->add(message); });
        }

        // усе, що прийшло з минулого виклику
        std::vector<Received> take() {
            return inbox_->take();
        }

        void send(PacketId id, const BinaryWriter& body = {}) {
            auto batch = protocol::encode(std::to_underlying(id), body.data());
            batch.erase(batch.begin());  // байт фрагмента прибирає Connection
            session->push(std::move(batch));
        }

        void acceptPacks() {
            BinaryWriter w;
            w.varuint(3);  // COMPLETED
            send(PacketId::RESOURCE_PACK_CLIENT_RESPONSE, w);
        }

        void askRadius(int radius) {
            BinaryWriter w;
            w.varint(radius);
            w.u8(32);
            send(PacketId::REQUEST_CHUNK_RADIUS, w);
        }

        // проходить увесь вхід, поки гравець не опиниться у грі
        void join(server::Server& server, int radius = 4) {
            send(PacketId::LOGIN);
            acceptPacks();
            askRadius(radius);
            server.addSession(session);
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{20};
            server.tick();
            while (session->waitsForChunks()) {
                if (std::chrono::steady_clock::now() > deadline) {
                    throw std::runtime_error("чанки біля спавну так і не завантажилися");
                }
                std::this_thread::sleep_for(std::chrono::milliseconds{1});  // чанки готує фоновий потік
                server.tick();
            }
            if (beforeSpawn) {
                beforeSpawn();
            }
            send(PacketId::SET_LOCAL_PLAYER_AS_INITIALIZED);
            server.tick();
        }
        std::function<void()> beforeSpawn;  // що клієнт шле, коли світ уже отримав, але ще не з'явився

        // клієнт шле це щотіка: де стоїть, куди дивиться і що копає
        void move(protocol::Vec3 feet, const std::vector<BlockAction>& actions = {}, float pitch = 0.f, float yaw = 0.f,
                  bool sneaking = false) {
            BinaryWriter w;
            w.f32(pitch);
            w.f32(yaw);
            w.vec3({feet.x, feet.y + protocol::EYE_HEIGHT, feet.z});
            w.f32(0.f);  // move vector
            w.f32(0.f);
            w.f32(yaw);                   // голова
            w.varuint(sneaking ? 1 : 0);  // прапорці
            if (sneaking) {
                w.varint(8);
            }
            w.varuint(1);  // миша
            w.varuint(0);
            w.varint(2);
            w.f32(0.f);
            w.f32(0.f);
            w.varuint(0);
            w.vec3({});
            w.boolean(false);  // без кліку
            w.boolean(false);  // без запиту до інвентаря
            w.boolean(!actions.empty());
            if (!actions.empty()) {
                w.varuint(actions.size());
                for (const auto& action : actions) {
                    w.varint(action.action);
                    w.blockPos(action.x, action.y, action.z);
                    w.varint(action.face);
                }
            }
            send(PacketId::PLAYER_AUTH_INPUT, w);
        }

        // миттєве ламання у творчості: Windows шле і PlayerAction, і дії в PlayerAuthInput
        void breakBlock(int x, int y, int z) {
            BinaryWriter w;
            w.varuint(1);  // runtime id
            w.varint(13);  // CREATIVE_DESTROY
            w.blockPos(x, y, z);
            send(PacketId::PLAYER_ACTION, w);
            move(session->position().value_or(session->spawn()),
                 {{.action = BlockAction::START, .x = x, .y = y, .z = z, .face = 1},
                  {.action = BlockAction::DESTROY, .x = x, .y = y, .z = z, .face = 1}});
        }

        // клац предметом зі швидкого слота по грані блока
        void click(int x, int y, int z, int face, int slot, float hitY = 0.f, bool repeated = false) {
            BinaryWriter w;
            w.varint(0);
            w.boolean(false);
            w.varuint(2);  // використання предмета
            w.varuint(0);
            w.varint(0);  // по блоку
            w.u8(repeated ? 2 : 1);  // кнопку тримають чи щойно натиснули
            w.blockPos(x, y, z);
            w.u8(static_cast<std::uint8_t>(face));
            w.varint(slot);
            w.u8(0);                 // рука
            w.le(std::uint16_t{0});  // предмет: сервер йому не вірить
            w.le(std::uint16_t{0});
            w.varuint(0);
            w.boolean(false);
            w.varuint(0);
            w.string("");
            w.vec3({});                  // де гравець
            w.vec3({0.5f, hitY, 0.5f});  // куди влучив
            send(PacketId::INVENTORY_TRANSACTION, w);
        }

        // удар по істоті; action 0: клац правою кнопкою
        void attack(std::uint64_t actor, int action = 1) {
            BinaryWriter w;
            w.varint(0);
            w.boolean(false);
            w.varuint(3);  // предмет по істоті
            w.varuint(0);
            w.varuint(actor);
            w.varint(action);
            w.varint(0);             // швидкий слот: сервер знає його сам
            w.u8(0);                 // рука
            w.le(std::uint16_t{0});  // предмет: сервер йому не вірить
            w.le(std::uint16_t{0});
            w.varuint(0);
            w.boolean(false);
            w.varuint(0);
            w.string("");
            w.vec3({});  // де гравець
            w.vec3({});  // куди влучив
            send(PacketId::INVENTORY_TRANSACTION, w);
        }

        // вибирає швидкий слот; window 119: ліва рука
        void hold(int slot, int window = 0) {
            BinaryWriter w;
            w.varuint(1);            // runtime id
            w.le(std::uint16_t{0});  // предмет: сервер йому не вірить
            w.le(std::uint16_t{0});
            w.varuint(0);
            w.boolean(false);
            w.varuint(0);
            w.string("");
            w.u8(static_cast<std::uint8_t>(slot));
            w.u8(static_cast<std::uint8_t>(slot));
            w.u8(static_cast<std::uint8_t>(window));
            send(PacketId::MOB_EQUIPMENT, w);
        }

        // викидання клавішею: count предметів id зі слота
        void drop(int slot, int id, int count) {
            BinaryWriter w;
            const auto stack = [&w](int item, int amount) {
                w.le(static_cast<std::uint16_t>(item));
                w.le(static_cast<std::uint16_t>(amount));
                w.varuint(0);
                w.boolean(false);
                w.varuint(0);
                w.string("");
            };
            w.varint(0);
            w.boolean(false);
            w.varuint(0);  // звичайна зміна інвентаря
            w.varuint(2);
            w.varuint(2);  // у світі з'явився
            w.boolean(false);
            w.boolean(true);
            w.varuint(0);
            w.varuint(0);
            stack(0, 0);
            stack(id, count);
            w.varuint(0);  // у слоті зник
            w.boolean(true);
            w.u8(0);
            w.boolean(false);
            w.varuint(static_cast<std::uint64_t>(slot));
            stack(id, count);
            stack(0, 0);
            send(PacketId::INVENTORY_TRANSACTION, w);
        }

        void chat(std::string_view text, std::string_view author = "самозванець") {
            BinaryWriter w;
            w.boolean(false);
            w.u8(1);  // автор + текст
            w.u8(1);  // чат
            w.string(author);
            w.string(text);
            send(PacketId::TEXT, w);
        }

        void command(std::string_view line) {
            BinaryWriter w;
            w.string(line);
            send(PacketId::COMMAND_REQUEST, w);
        }

        const std::shared_ptr<server::Session> session = std::make_shared<server::Session>();

    private:
        std::shared_ptr<Inbox> inbox_ = std::make_shared<Inbox>();
    };

    inline std::size_t countOf(const std::vector<Received>& packets, PacketId id) {
        return static_cast<std::size_t>(std::ranges::count(packets, id, &Received::id));
    }

    inline bool has(const std::vector<Received>& packets, PacketId id) {
        return countOf(packets, id) > 0;
    }

    inline std::vector<ShownBlock> shownBlocks(const std::vector<Received>& packets, int layer = 0) {
        std::vector<ShownBlock> result;
        for (const auto& packet : packets) {
            if (packet.id != PacketId::UPDATE_BLOCK) {
                continue;
            }
            auto r = packet.reader();
            const int x = static_cast<int>(r.varint());
            const int y = static_cast<int>(r.varint());
            const int z = static_cast<int>(r.varint());
            const auto block = static_cast<std::int32_t>(r.varuint());
            r.varuint();  // прапорці
            if (static_cast<int>(r.varuint()) == layer) {
                result.push_back({x, y, z, block});
            }
        }
        return result;
    }

    struct ShownText {
        std::string author;  // порожньо: пише сам сервер
        std::string message;

        bool operator==(const ShownText&) const = default;
    };

    inline std::vector<ShownText> shownTexts(const std::vector<Received>& packets) {
        std::vector<ShownText> result;
        for (const auto& packet : packets) {
            if (packet.id != PacketId::TEXT) {
                continue;
            }
            auto r = packet.reader();
            r.boolean();
            const bool withAuthor = r.u8() == 1;
            r.u8();
            ShownText text;
            if (withAuthor) {
                text.author = r.string();
            }
            text.message = r.string();
            result.push_back(std::move(text));
        }
        return result;
    }
}  // namespace gc::test
