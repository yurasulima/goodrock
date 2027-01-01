#include "AvailableCommandsPacket.hpp"

#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

namespace gc::protocol {
    namespace {
        // тип параметра: один із прапорців разом із номером
        constexpr std::uint32_t VALID = 0x100000;      // є в кожного параметра
        constexpr std::uint32_t FROM_ENUM = 0x200000;  // решта числа це номер енама
        constexpr std::uint32_t TYPE_INTEGER = 1;
        constexpr std::uint32_t TYPE_STRING = 56;
        constexpr std::uint32_t TYPE_RAW_TEXT = 70;  // усе до кінця рядка

        constexpr std::uint32_t NO_ALIASES = std::numeric_limits<std::uint32_t>::max();

        // Слова всіх енамів лежать одним списком без повторів, а енам зберігає лише їхні номери
        class EnumTable {
        public:
            // номер енама; дві однакові назви означають той самий енам
            std::uint32_t add(const command::Enum& source) {
                const auto [it, added] =
                    enumIndexes_.try_emplace(source.name, static_cast<std::uint32_t>(enums_.size()));
                if (added) {
                    std::vector<std::uint32_t> indexes;
                    for (const auto& value : source.values) {
                        indexes.push_back(addValue(value));
                    }
                    enums_.emplace_back(source.name, std::move(indexes));
                }
                return it->second;
            }
            void writeValues(BinaryWriter& writer) const {
                writer.varuint(values_.size());
                for (const auto& value : values_) {
                    writer.string(value);
                }
            }
            void writeEnums(BinaryWriter& writer) const {
                writer.varuint(enums_.size());
                for (const auto& [name, indexes] : enums_) {
                    writer.string(name);
                    writer.varuint(indexes.size());
                    for (const auto index : indexes) {
                        writer.le(index);
                    }
                }
            }

        private:
            std::uint32_t addValue(const std::string& value) {
                const auto [it, added] =
                    valueIndexes_.try_emplace(value, static_cast<std::uint32_t>(values_.size()));
                if (added) {
                    values_.push_back(value);
                }
                return it->second;
            }

            std::vector<std::string> values_;
            std::vector<std::pair<std::string, std::vector<std::uint32_t>>> enums_;
            std::map<std::string, std::uint32_t> valueIndexes_;
            std::map<std::string, std::uint32_t> enumIndexes_;
        };

        std::uint32_t typeOf(const command::Parameter& parameter, EnumTable& enums) {
            switch (parameter.kind) {
                case command::Kind::INTEGER:
                    return VALID | TYPE_INTEGER;
                case command::Kind::TEXT:
                    return VALID | TYPE_RAW_TEXT;
                case command::Kind::CHOICE:
                    return VALID | FROM_ENUM | enums.add(parameter.choices);
                case command::Kind::WORD:
                    break;
            }
            return VALID | TYPE_STRING;
        }
    }  // namespace

    void AvailableCommandsPacket::write(BinaryWriter& writer) const {
        // енами йдуть у пакеті перед командами, але які вони, видно лише з команд
        EnumTable enums;
        BinaryWriter list;
        list.varuint(commands_.size());
        for (const auto& [name, command] : commands_) {
            list.string(name);
            list.string(command.description);
            list.le(std::uint16_t{0});  // прапорці
            list.string("any");         // кому дозволена: усім
            list.le(NO_ALIASES);
            list.varuint(0);  // ланцюжки, як у /execute
            list.varuint(command.overloads.size());
            for (const auto& overload : command.overloads) {
                list.boolean(false);  // не ланцюжок
                list.varuint(overload.parameters.size());
                for (const auto& parameter : overload.parameters) {
                    list.string(parameter.name);
                    list.le(typeOf(parameter, enums));
                    list.boolean(parameter.optional);
                    list.u8(0);  // додаткові налаштування показу
                }
            }
        }

        enums.writeValues(writer);
        writer.varuint(0);  // слова ланцюжків
        writer.varuint(0);  // суфікси чисел
        enums.writeEnums(writer);
        writer.varuint(0);  // ланцюжки
        writer.bytes(list.data());
        writer.varuint(0);  // енами, які можна міняти під час гри
        writer.varuint(0);  // обмеження
    }
}  // namespace gc::protocol