#pragma once

#include "command/CommandRegistry.hpp"

namespace gc::server {
    class Server;

    // додає всі команди ядра
    void addCommands(command::CommandRegistry& commands, Server& server);
}  // namespace gc::server