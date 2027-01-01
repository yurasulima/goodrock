#pragma once

#include <cstdint>
#include <functional>
#include <initializer_list>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <variant>

namespace goodrock {
    // збільшуємо щоразу, коли міняється будь-який клас у цьому файлі
    inline constexpr int API_VERSION = 4;

    struct Position {
        int x = 0;
        int y = 0;
        int z = 0;
    };

    struct Vec3 {
        float x = 0.f;
        float y = 0.f;
        float z = 0.f;
    };

    // точка картинки
    struct Color {
        std::uint8_t red = 0;
        std::uint8_t green = 0;
        std::uint8_t blue = 0;
        std::uint8_t alpha = 255;  // 0: прозора
    };

    inline constexpr int MAP_SIZE = 128;  // мапа завжди 128×128 точок

    // Живе, поки триває подія. Щоб запам'ятати гравця, зберігай id(), а не посилання
    class Player {
    public:
        virtual std::uint64_t id() const = 0;
        virtual std::string_view name() const = 0;
        virtual Position position() const = 0;
        virtual Vec3 exactPosition() const = 0;
        virtual void setPosition(Vec3 position) = 0;
        virtual float pitch() const = 0;
        virtual float yaw() const = 0;
        virtual float headYaw() const = 0;
        virtual bool isSneaking() const = 0;
        virtual bool isSprinting() const = 0;
        virtual void resetFall() = 0;
        virtual bool isCreative() const = 0;
        virtual void send(std::string_view text) = 0;
        // false: немає такого предмета або влізло не все
        virtual bool give(std::string_view item, int count) = 0;
        // мапа з картинкою; false: немає такої картинки або місця в інвентарі
        virtual bool giveMap(std::string_view picture) = 0;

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
        virtual std::string blockProperty(Position where, std::string_view property) const = 0;
        // false: немає такого блока або чанк не завантажений
        virtual bool setBlock(Position where, std::string_view block) = 0;
        virtual std::vector<std::reference_wrapper<Player>> players() = 0;

        // Ставить моба ногами в блок where. walks: чи блукає, чи стоїть на місці.
        // false: ядро такого моба не знає. Моби не зберігаються, після перезапуску їх треба ставити знову
        virtual bool spawnMob(std::string_view mob, Position where, bool walks = true) = 0;

        // Картинки для мап. Назва одна на всі моди, тому починай її з назви свого: "hello:logo".
        // Картинка зберігається у світі, тож мапа не зникне, навіть якщо мод прибрати.
        // Давати ту саму картинку щоразу в onEnable можна: вдруге вона не записується.
        // Якщо така назва вже є, картинка заміниться на всіх мапах одразу.

        // MAP_SIZE * MAP_SIZE точок, рядок за рядком згори; false: їх не стільки
        virtual bool setMap(std::string_view picture, std::span<const Color> pixels) = 0;
        // PNG чи JPEG будь-якого розміру, шлях від папки сервера; false: не прочиталося, причина в лозі
        virtual bool loadMap(std::string_view picture, std::string_view file) = 0;

    protected:
        ~Server() = default;
    };

    // номер блока для генератора; назву перетворюємо на номер один раз, а не для кожного блока
    using BlockId = std::int32_t;

    // одна властивість блока: {"pillar_axis", "x"}, {"open_bit", true}, {"growth", 7}
    struct BlockState {
        std::string_view name;
        std::variant<bool, int, std::string_view> value;
    };

    // чанк, який зараз генерується: x і z від 0 до 15, y від -64 до 319, спершу все повітря
    class Chunk {
    public:
        virtual void setBlock(int x, int y, int z, BlockId block) = 0;
        // стовпчик від fromY до toY включно
        virtual void fill(int x, int z, int fromY, int toY, BlockId block) = 0;
        // табличка з текстом, рядки розділяє \n; sign: блок таблички, наприклад minecraft:standing_sign
        virtual void setSign(int x, int y, int z, BlockId sign, std::string_view text) = 0;
        // рамка з предметом (назва предмета); якщо предмета немає в ядрі — ставить паличку та табличку signBlock з підписом
        virtual void setFrame(int x, int y, int z, BlockId frame, std::string_view item, BlockId signBlock = 0, std::string_view fallbackText = {}) = 0;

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
        // false: зміни в чанках не зберігаються, світ щоразу такий, як його створив генератор
        virtual bool keepsChanges() const {
            return true;
        }
    };

    using GeneratorFactory = std::function<std::unique_ptr<Generator>(std::uint32_t seed)>;

    // що мод додає до гри, поки світу ще немає
    class Registry {
    public:
        virtual BlockId block(std::string_view name) const = 0;  // виняток, якщо такого блока немає
        // Той самий блок з іншими властивостями: block("minecraft:oak_log", {{"pillar_axis", "x"}}).
        // Властивість чи значення, яких у блока немає, пропускає
        virtual BlockId block(std::string_view name, std::initializer_list<BlockState> states) const = 0;
        virtual bool hasBlock(std::string_view name) const = 0;
        virtual bool hasMob(std::string_view name) const = 0;
        virtual bool hasItem(std::string_view name) const = 0;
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
