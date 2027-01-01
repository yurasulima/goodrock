#pragma once

#include <map>
#include <string>
#include <string_view>

#include "Command.hpp"

namespace gc::command {
    class CommandRegistry {
    public:
        void add(Command command);  // std::logic_error, якщо така вже є
        // line без "/"; false, якщо такої команди немає
        bool run(const Source& source, std::string_view line) const;
        const std::map<std::string, Command>& all() const {
            return commands_;
        }

    private:
        std::map<std::string, Command> commands_;
    };
}  // namespace gc::command