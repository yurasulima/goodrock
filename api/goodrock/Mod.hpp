#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string_view>

namespace goodrock {
    // збільшуємо щоразу, коли міняється будь-який клас у цьому файлі
    inline constexpr int API_VERSION = 1;

    struct Position {
        int x = 0;
        int y = 0;
        int z = 0;
    };

    // Живе, поки триває подія. Щоб запам'ятати гравця, зберігай id(), а не посилання
    class Player {
    public:
        virtual std::uint64_t id() const = 0;
        virtual std::string_view name() const = 0;
        virtual Position position() const = 0;
        virtual bool isCreative() const = 0;
        virtual void send(std::string_view text) = 0;
        // false: немає такого предмета або влізло не все
        virtual bool give(std::string_view item, int count) = 0;

    protected:
        ~Player() = default;
    };

    using Command = std::function<void(Player& player, std::string_view arguments)>;

    class Server {
    public:
        virtual void log(std::string_view text) = 0;
        virtual void broadcast(std::string_view text) = 0;
        virtual void addCommand(std::string_view name, Command command) = 0;  // назва без "/"
        virtual std::string_view blockAt(Position where) const = 0;           // порожньо, якщо блок невідомий
        // false: немає такого блока або чанк не завантажений
        virtual bool setBlock(Position where, std::string_view block) = 0;

    protected:
        ~Server() = default;
    };

    // номер блока для генератора; назву перетворюємо на номер один раз, а не для кожного блока
    using BlockId = std::int32_t;

    // чанк, який зараз генерується: x і z від 0 до 15, y від -64 до 319, спершу все повітря
    class Chunk {
    public:
        virtual void setBlock(int x, int y, int z, BlockId block) = 0;
        // стовпчик від fromY до toY включно
        virtual void fill(int x, int z, int fromY, int toY, BlockId block) = 0;

    protected:
        ~Chunk() = default;
    };

    // Методи викликають кілька фонових потоків одразу, тому вони const.
    // Той самий сід має завжди давати той самий світ, у якому б порядку не йшли чанки
    class Generator {
    public:
        virtual ~Generator() = default;

        virtual void generate(Chunk& chunk, int chunkX, int chunkZ) const = 0;
        virtual int surfaceHeight(int x, int z) const = 0;  // y найвищого блока землі
        virtual Position spawn() const = 0;                 // блок, у якому ноги гравця
    };

    using GeneratorFactory = std::function<std::unique_ptr<Generator>(std::uint32_t seed)>;

    // що мод додає до гри, поки світу ще немає
    class Registry {
    public:
        virtual BlockId block(std::string_view name) const = 0;  // виняток, якщо такого блока немає
        virtual void addGenerator(std::string_view name, GeneratorFactory make) = 0;

    protected:
        ~Registry() = default;
    };

    // Усі методи, крім onLoad, викликає ігровий потік. false у bool-методах скасовує дію
    class Mod {
    public:
        virtual ~Mod() = default;

        virtual void onLoad(Registry&) {}  // до створення світу
        virtual void onEnable(Server&) {}  // світ уже є
        virtual void onTick() {}
        virtual void onJoin(Player&) {}
        virtual void onLeave(Player&) {}
        virtual bool onChat(Player&, std::string_view) {
            return true;
        }
        virtual bool onBreak(Player&, Position, std::string_view) {
            return true;
        }
        virtual bool onPlace(Player&, Position, std::string_view) {
            return true;
        }
    };
}  // namespace goodrock

#ifdef _WIN32
#define GOODROCK_EXPORT extern "C" __declspec(dllexport)
#else
#define GOODROCK_EXPORT extern "C"
#endif

// Один рядок у кінці мода: через ці функції сервер його створює і знищує
#define GOODROCK_MOD(Type)                                     \
    GOODROCK_EXPORT int goodrockApiVersion() {                 \
        return goodrock::API_VERSION;                          \
    }                                                          \
    GOODROCK_EXPORT goodrock::Mod* goodrockCreate() {          \
        return new Type;                                       \
    }                                                          \
    GOODROCK_EXPORT void goodrockDestroy(goodrock::Mod* mod) { \
        delete mod;                                            \
    }
