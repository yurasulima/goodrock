#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace gc::storage {

    using Bytes = std::vector<std::uint8_t>;
    struct Record {
        std::string key;
        Bytes value;
    };

    // скільки займає база, у байтах
    struct StoreUsage {
        std::uint64_t unwritten = 0;  // нові записи, ще не викладені у файли бази
        std::uint64_t cache = 0;      // нещодавно прочитане
        std::uint64_t indexes = 0;    // де що лежить у файлах
        std::uint64_t disk = 0;

        std::uint64_t memory() const {
            return unwritten + cache + indexes;
        }
    };

    // Сховище «ключ -> байти». Решта коду знає лише цей інтерфейс, а не конкретну базу.
    // Методи можна викликати з різних потоків одночасно. Помилка бази: виняток.
    class KeyValueStore {
    public:
        virtual ~KeyValueStore() = default;

        // nullopt, якщо такого ключа немає
        virtual std::optional<Bytes> get(const std::string& key) const = 0;
        // записує або все, або нічого
        virtual void put(const std::vector<Record>& records) = 0;

        // нулі, якщо сховище цього не рахує
        virtual StoreUsage usage() const {
            return {};
        }
    };
}  // namespace gc::storage
