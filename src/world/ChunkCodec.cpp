#include "ChunkCodec.hpp"

#include <algorithm>
#include <ranges>
#include <span>
#include <stdexcept>
#include <utility>
#include <variant>

#include "core/BinaryStream.hpp"
#include "item/Items.hpp"

namespace gc::world {
    namespace {
        constexpr std::uint8_t VERSION = 5;  // збільшити, якщо зміниться формат

        void packStorage(core::BinaryWriter& w, const PalettedStorage& storage) {
            w.u8(static_cast<std::uint8_t>(storage.bits()));
            w.varuint(storage.palette().size());
            for (const auto block : storage.palette()) {
                w.i32(block);
            }
            for (const auto word : storage.words()) {
                w.le(word);
            }
        }

        PalettedStorage unpackStorage(core::BinaryReader& r) {
            const int bits = r.u8();
            const auto paletteSize = r.varuint();
            if (paletteSize > PalettedStorage::VOLUME) {
                throw std::runtime_error("завелика палітра");
            }
            std::vector<std::int32_t> palette(paletteSize);
            for (auto& block : palette) {
                block = r.i32();
            }
            std::vector<std::uint32_t> words(PalettedStorage::wordCount(bits));
            for (auto& word : words) {
                word = r.le<std::uint32_t>();
            }
            return PalettedStorage{bits, std::move(palette), std::move(words)};
        }

        // лише зайняті слоти: порожня скриня займає кілька байтів
        void packSlots(core::BinaryWriter& w, std::span<const ItemStack> slots) {
            w.varuint(slots.size());
            w.varuint(std::ranges::count_if(slots, [](const ItemStack& stack) { return !stack.empty(); }));
            for (std::size_t slot = 0; slot < slots.size(); ++slot) {
                const auto& stack = slots[slot];
                if (!stack.empty()) {
                    w.varuint(slot);
                    w.varint(stack.id);
                    w.u8(stack.count);
                    w.varuint(stack.damage);
                    w.varint(stack.map);  // з'явилося у версії 5
                }
            }
        }

        std::vector<ItemStack> unpackSlots(core::BinaryReader& r, int version) {
            constexpr std::size_t MAX_SLOTS = 256;
            const auto size = r.varuint();
            if (size > MAX_SLOTS) {
                throw std::runtime_error("забагато слотів у блоці");
            }
            std::vector<ItemStack> slots(size);
            for (auto left = r.varuint(); left > 0; --left) {
                auto& stack = slots.at(r.varuint());
                stack.id = static_cast<std::int16_t>(r.varint());
                stack.count = r.u8();
                stack.damage = static_cast<std::uint16_t>(r.varuint());
                stack.map = version >= 5 ? r.varint() : 0;
                stack.stackId = nextStackId();
                if (!items().find(stack.id)) {
                    stack = {};  // предмет прибрали з гри
                }
            }
            return slots;
        }

        void packEntity(core::BinaryWriter& w, const Container& container) {
            packSlots(w, container.slots);
            w.varint(container.pairX);  // з'явилося у версії 3
            w.varint(container.pairZ);
        }

        void packEntity(core::BinaryWriter& w, const Furnace& furnace) {
            packSlots(w, furnace.slots);
            w.varuint(furnace.burnLeft);
            w.varuint(furnace.burnTotal);
            w.varuint(furnace.cooked);
        }
        void packEntity(core::BinaryWriter&, const EnderChest&) {}  // предмети зберігаються з гравцем

        void packEntity(core::BinaryWriter& w, const ItemFrame& frame) {
            packSlots(w, frame.slots);
            w.varuint(static_cast<std::uint64_t>(frame.turns));
        }

        void packEntity(core::BinaryWriter& w, const Sign& sign) {
            w.string(sign.text);
        }

        void packEntity(core::BinaryWriter& w, const BedData& bed) {
            w.u8(bed.color);
        }

        Container unpackContainer(core::BinaryReader& r, int version) {
            Container container{unpackSlots(r, version)};
            if (version >= 3) {
                container.pairX = static_cast<std::int8_t>(r.varint());
                container.pairZ = static_cast<std::int8_t>(r.varint());
            }
            return container;
        }

        Furnace unpackFurnace(core::BinaryReader& r, int version) {
            Furnace furnace;
            std::ranges::copy(unpackSlots(r, version) | std::views::take(furnace.slots.size()), furnace.slots.begin());
            furnace.burnLeft = static_cast<int>(r.varuint());
            furnace.burnTotal = static_cast<int>(r.varuint());
            furnace.cooked = static_cast<int>(r.varuint());
            return furnace;
        }

        ItemFrame unpackFrame(core::BinaryReader& r, int version) {
            ItemFrame frame;
            std::ranges::copy(unpackSlots(r, version) | std::views::take(frame.slots.size()), frame.slots.begin());
            frame.turns = static_cast<int>(r.varuint() % 8);
            return frame;
        }

        // kind: місце в списку BlockEntity
        BlockEntity unpackEntity(core::BinaryReader& r, int kind, int version) {
            switch (kind) {
                case 0:
                    return unpackContainer(r, version);
                case 1:
                    return unpackFurnace(r, version);
                case 2:
                    return EnderChest{};
                case 3:
                    return unpackFrame(r, version);
                case 4:
                    return Sign{.slots = {}, .text = r.string()};

                case 5:
                    return BedData{.slots = {}, .color = r.u8()};
                default:
                    throw std::runtime_error("невідома блок-сутність");
            }
        }
    }  // namespace

    std::string chunkKey(int cx, int cz) {
        return "chunk:" + std::to_string(cx) + ":" + std::to_string(cz);
    }

    std::vector<std::uint8_t> packChunk(const Chunk& chunk) {
        core::BinaryWriter w;
        w.u8(VERSION);
        for (const auto& storage : chunk.subChunks()) {
            packStorage(w, storage);
        }
        w.varuint(chunk.entities().size());  // з'явилося у версії 2
        for (const auto& [cell, entity] : chunk.entities()) {
            w.varuint(cell);
            w.u8(static_cast<std::uint8_t>(entity.index()));
            std::visit([&w](const auto& data) { packEntity(w, data); }, entity);
        }
        w.varuint(chunk.liquids().size());  // з'явилося у версії 4
        for (const auto& [cube, storage] : chunk.liquids()) {
            w.u8(static_cast<std::uint8_t>(cube));
            packStorage(w, storage);
        }
        return w.data();
    }

    Chunk unpackChunk(std::span<const std::uint8_t> data) {
        core::BinaryReader r{data};
        const int version = r.u8();
        if (version < 1 || version > VERSION) {
            throw std::runtime_error("невідома версія чанка");
        }
        std::vector<PalettedStorage> subChunks;
        for (int i = 0; i < Chunk::SUB_CHUNKS; ++i) {
            subChunks.push_back(unpackStorage(r));
        }
        Chunk chunk{std::move(subChunks)};
        // у версії 1 скринь ще не було, тому там читати нічого
        for (auto left = version >= 2 ? r.varuint() : 0; left > 0; --left) {
            const auto cell = static_cast<std::uint32_t>(r.varuint());
            const int kind = r.u8();
            chunk.setEntity(cell, unpackEntity(r, kind, version));
        }
        for (auto left = version >= 4 ? r.varuint() : 0; left > 0; --left) {
            const int cube = r.u8();
            if (cube >= Chunk::SUB_CHUNKS) {
                throw std::runtime_error("вода поза чанком");
            }
            chunk.setLiquids(cube, unpackStorage(r));
        }
        return chunk;
    }
}  // namespace gc::world
