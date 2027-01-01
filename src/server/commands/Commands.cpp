#include "Commands.hpp"

namespace gc::server {
    // кожна у своєму файлі поруч
    void addTimeCommand(command::CommandRegistry& commands, Server& server);

    void addCommands(command::CommandRegistry& commands, Server& server) {
        addTimeCommand(commands, server);
    }
}  // namespace gc::server