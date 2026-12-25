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

    // Сховище «ключ -> байти». Решта коду знає лише цей інтерфейс, а не конкретну базу.
    // Методи можна викликати з різних потоків одночасно. Помилка бази: виняток.
    class KeyValueStore {
    public:
        virtual ~KeyValueStore() = default;

        // nullopt, якщо такого ключа немає
        virtual std::optional<Bytes> get(const std::string& key) const = 0;
        // записує або все, або нічого
        virtual void put(const std::vector<Record>& records) = 0;
    };
}  // namespace gc::storage
