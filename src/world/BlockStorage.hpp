    #pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#include <random>
#include "core/Types.hpp"
#include "Chunk.hpp"
#include "ChunkSource.hpp"
#include "block/BlockRegistry.hpp"

namespace gc::world {
    struct ChunkCopy {
        int cx, cz;
        Chunk chunk;
    };

    struct BlockChange {
        int x, y, z;
        std::int32_t block;
        int layer = 0;  // 0: сам блок, 1: вода, у якій він стоїть
    };

    // що лежить у завантажених чанках
    struct StorageUsage {
        std::size_t memory = 0;       // байтів, приблизно
        std::size_t cubes = 0;        // 16x16x16
        std::size_t uniform = 0;      // куби з одного блока: на них майже не йде пам'яті
        std::size_t liquids = 0;      // куби з другим шаром для води
        std::size_t randomTicks = 0;  // куби, де є кому рости чи сохнути
        std::size_t entities = 0;     // скрині, печі та інші блоки з даними
        std::size_t modified = 0;     // чанки, змінені після останнього збереження
        std::size_t saving = 0;       // чанки, що саме зараз пишуться на диск
    };

    // порожні дані для щойно поставленого блока; нічого, якщо він їх не потребує
    std::optional<BlockEntity> newEntity(const BlockRegistry& types, const Block& block);

    class BlockStorage {
    public:
        using ChunkMap = std::unordered_map<std::uint64_t, Chunk>;

        // завантажує чанки в радіусі від (0, 0)
        explicit BlockStorage(int radius, const ChunkSource& source = ChunkSource{});

        // поза чанками та поза висотою світу повертає повітря
        std::int32_t getBlock(int x, int y, int z) const;
        // вода, у якій стоїть блок; повітря, якщо він сухий
        std::int32_t getLiquid(int x, int y, int z) const;
        bool isSolid(int x, int y, int z) const {
            return types_.isSolid(getBlock(x, y, z));
        }
        // false, якщо там немає чанка або y поза світом.
        // Вода лишається сама: двері у воді стають мокрими, а на місці зламаних знову вода
        bool setBlock(int x, int y, int z, std::int32_t block);

        // Наливає воду в блок, що може в ній стояти, або забирає її звідти, якщо liquid це повітря.
        // false, якщо цей блок води не тримає або вона там уже така
        bool setLiquid(int x, int y, int z, std::int32_t liquid);

        std::vector<BlockChange> takeChanges() {
            return std::exchange(changes_, {});
        }
        // Де щось змінилося з минулого виклику: вода поруч може потекти.
        // Сюди ж потрапляє течія з щойно завантажених чанків, бо вона могла не встигнути дійти до кінця
        std::vector<core::BlockPos> takeTouched() {
            return std::exchange(touched_, {});
        }
        // Випадкові тіки: бере один випадковий блок із кожного куба, де є кому рости чи сохнути,
        // і віддає ті, що справді мають RandomTicks
        std::vector<core::BlockPos> pickRandomTicks(std::mt19937& random);
        // чанки, що з'явилися з минулого виклику
        std::vector<std::pair<int, int>> takeLoaded() {
            return std::exchange(loaded_, {});
        }
        // Дані блока: вміст скрині тощо; nullptr, якщо їх немає.
        // З'являються й зникають самі, разом із блоком
        const BlockEntity* entity(int x, int y, int z) const;
        // те саме, але для зміни: чанк потрапить у наступне збереження
        BlockEntity* editEntity(int x, int y, int z);
        const BlockRegistry& types() const {
            return types_;
        }

        // nullptr, якщо чанк не завантажений
        const Chunk* chunk(int cx, int cz) const {
            const auto it = chunks_.find(key(cx, cz));
            return it == chunks_.end() ? nullptr : &it->second;
        }
        std::size_t size() const {
            return chunks_.size();
        }
        // обходить усі чанки, тож не для кожного тіка
        StorageUsage usage() const;
        // тільки з послідовної фази
        void insert(int cx, int cz, Chunk chunk) {
            const auto [it, isNew] = chunks_.try_emplace(key(cx, cz), std::move(chunk));
            if (isNew) {
                loaded_.emplace_back(cx, cz);
                findRandomTicks(cx, cz, it->second);  // chunk уже порожній
                findFlowing(cx, cz);
            }
        }
        // Прибирає збережені чанки, для яких needed(cx, cz) каже false, і віддає їх.
        // Звільняти їхню пам'ять довго, тож сервер робить це у фоні
        template <class Fn>
        std::vector<ChunkMap::node_type> unload(Fn needed) {
            std::vector<ChunkMap::node_type> removed;
            for (auto it = chunks_.begin(); it != chunks_.end();) {
                const auto current = it++;  // extract зіпсує лише current, а it уже на наступному
                const auto id = current->first;
                const int cx = static_cast<std::int32_t>(id >> 32);
                const int cz = static_cast<std::int32_t>(id);
                if (!modified_.contains(id) && !saving_.contains(id) && !needed(cx, cz)) {
                    removed.push_back(chunks_.extract(current));
                }
            }
            return removed;
        }

        // копії змінених чанків; далі треба викликати endSave
        std::vector<ChunkCopy> beginSave();
        void endSave(bool ok);

    private:
        void updateEntity(Chunk& chunk, std::uint32_t cell, std::int32_t before, std::int32_t after) const;
        bool isWaterloggable(std::int32_t block) const;
        bool hasRandomTicks(std::int32_t block) const;
        void findFlowing(int cx, int cz);
        void findRandomTicks(int cx, int cz, const Chunk& chunk);
        static std::uint64_t key(int cx, int cz) {
            return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(cx)) << 32) | static_cast<std::uint32_t>(cz);
        }
        std::vector<std::pair<int, int>> loaded_;
        BlockRegistry types_ = vanillaBlocks();
        ChunkMap chunks_;
        std::unordered_map<std::uint64_t, std::uint32_t> randomTickCubes_;  // чанк і біти його кубів, де є RandomTicks
        std::vector<BlockChange> changes_;
        std::vector<core::BlockPos> touched_;
        std::unordered_set<std::uint64_t> modified_;  // змінені, ще не збережені
        std::unordered_set<std::uint64_t> saving_;    // саме зараз пишуться на диск
    };
}  // namespace gc::world
