#pragma once

#include <cstddef>
#include <entt/entity/entity.hpp>
#include <functional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace gc::command {
    // що не так із командою; текст побачить гравець
    struct CommandError : std::runtime_error {
        using std::runtime_error::runtime_error;
    };

    // список слів, з яких гравець вибирає одне
    struct Enum {
        std::string name;  // під цією назвою його знатиме клієнт
        std::vector<std::string> values;
    };

    enum class Kind { INTEGER, WORD, TEXT, CHOICE };  // TEXT: усе до кінця рядка

    struct Parameter {
        std::string name;
        Kind kind;
        Enum choices = {};  // лише для CHOICE
        bool optional = false;  // після такого можуть іти лише такі самі
    };

    inline Parameter integer(std::string name) {
        return {.name = std::move(name), .kind = Kind::INTEGER};
    }
    inline Parameter word(std::string name) {
        return {.name = std::move(name), .kind = Kind::WORD};
    }
    inline Parameter text(std::string name) {
        return {.name = std::move(name), .kind = Kind::TEXT};
    }
    inline Parameter choice(std::string name, Enum choices) {
        return {.name = std::move(name), .kind = Kind::CHOICE, .choices = std::move(choices)};
    }
    // слово, яке треба написати саме так, як-от set у /time set
    inline Parameter literal(const std::string& value) {
        return choice(value, {.name = value, .values = {value}});
    }
    inline Parameter optional(Parameter parameter) {
        parameter.optional = true;
        return parameter;
    }

    using Value = std::variant<int, std::string>;

    // розібрані аргументи, у тому самому порядку, що й параметри
    class Arguments {
    public:
        void add(Value value) {
            values_.push_back(std::move(value));
        }
        std::size_t size() const {
            return values_.size();
        }
        template <class T>
        const T& get(std::size_t index) const {
            return std::get<T>(values_.at(index));
        }

    private:
        std::vector<Value> values_;
    };

    // хто виконує команду
    struct Source {
        entt::entity entity = entt::null;  // null: не гравець, а консоль
        std::function<void(std::string_view)> reply;
    };

    using Handler = std::function<void(const Source& source, const Arguments& arguments)>;

    struct Overload {
        std::vector<Parameter> parameters;
        Handler run;
    };

    struct Command {
        std::string name;  // без "/"
        std::string description;
        std::vector<Overload> overloads;
    };
}  // namespace gc::command