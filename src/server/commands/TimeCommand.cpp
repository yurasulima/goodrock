#include <string>

#include "command/CommandRegistry.hpp"
#include "game/WorldTime.hpp"
#include "server/Server.hpp"

namespace gc::server {
    using namespace command;

    void addTimeCommand(CommandRegistry& commands, Server& server) {
        // години, які стоять за цими словами, знає game::parseTimeChange
        const Enum timeOfDay{.name = "TimeSpec", .values = {"day", "noon", "night", "midnight"}};

        commands.add({
            .name = "time",
            .description = "Змінює час світу",
            .overloads = {
                {{literal("set"), integer("amount")},
                 [&server](const Source& source, const Arguments& arguments) {
                     server.changeTime(source, {.add = false, .ticks = arguments.get<int>(1)});
                 }},
                {{literal("set"), choice("time", timeOfDay)},
                 [&server](const Source& source, const Arguments& arguments) {
                     server.changeTime(source, *game::parseTimeChange("set " + arguments.get<std::string>(1)));
                 }},
                {{literal("add"), integer("amount")},
                 [&server](const Source& source, const Arguments& arguments) {
                     server.changeTime(source, {.add = true, .ticks = arguments.get<int>(1)});
                 }},
            },
        });
    }
}  // namespace gc::server