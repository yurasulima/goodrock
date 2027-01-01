#include "CommandRegistry.hpp"

#include <algorithm>
#include <charconv>
#include <format>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace gc::command {
    namespace {
        // відрізає від рядка слово за словом
        class Reader {
        public:
            explicit Reader(std::string_view line) : rest_{line} {
                skipSpaces();
            }
            bool done() const {
                return rest_.empty();
            }
            // слово до пробілу або кілька слів у лапках
            std::string word() {
                std::string result;
                if (rest_.starts_with('"')) {
                    const auto end = rest_.find('"', 1);
                    if (end == std::string_view::npos) {
                        throw CommandError{"немає закритих лапок"};
                    }
                    result = rest_.substr(1, end - 1);
                    rest_.remove_prefix(end + 1);
                } else {
                    const auto end = std::min(rest_.find(' '), rest_.size());
                    result = rest_.substr(0, end);
                    rest_.remove_prefix(end);
                }
                skipSpaces();
                return result;
            }
            std::string all() {
                return std::string{std::exchange(rest_, {})};
            }

        private:
            void skipSpaces() {
                rest_.remove_prefix(std::min(rest_.find_first_not_of(' '), rest_.size()));
            }

            std::string_view rest_;
        };

        int parseInteger(const std::string& word) {
            int value = 0;
            const auto* end = word.data() + word.size();
            const auto [stopped, error] = std::from_chars(word.data(), end, value);
            if (error != std::errc{} || stopped != end) {
                throw CommandError{std::format("«{}» не ціле число", word)};
            }
            return value;
        }

        Value parseValue(const Parameter& parameter, Reader& reader) {
            if (parameter.kind == Kind::TEXT) {
                return reader.all();
            }
            auto word = reader.word();
            if (parameter.kind == Kind::INTEGER) {
                return parseInteger(word);
            }
            if (parameter.kind == Kind::CHOICE && !std::ranges::contains(parameter.choices.values, word)) {
                throw CommandError{std::format("«{}» тут не підходить", word)};
            }
            return word;
        }

        // дописує в arguments усе, що встиг розібрати до помилки
        void parse(const Overload& overload, Reader reader, Arguments& arguments) {
            for (const auto& parameter : overload.parameters) {
                if (reader.done()) {
                    if (parameter.optional) {
                        return;
                    }
                    throw CommandError{"команда не дописана"};
                }
                arguments.add(parseValue(parameter, reader));
            }
            if (!reader.done()) {
                throw CommandError{std::format("зайве в кінці: {}", reader.all())};
            }
        }

        std::string usage(const Command& command) {
            std::string result;
            for (const auto& overload : command.overloads) {
                result += "\n§7/" + command.name;
                for (const auto& parameter : overload.parameters) {
                    std::string shown = parameter.name;
                    if (parameter.kind == Kind::CHOICE) {
                        shown.clear();
                        for (const auto& value : parameter.choices.values) {
                            shown += (shown.empty() ? "" : "|") + value;
                        }
                    }
                    const bool exact = parameter.kind == Kind::CHOICE && parameter.choices.values.size() == 1;
                    if (parameter.optional) {
                        result += " [" + shown + "]";
                    } else {
                        result += exact ? " " + shown : " <" + shown + ">";
                    }
                }
            }
            return result;
        }
    }  // namespace

    void CommandRegistry::add(Command command) {
        const auto name = command.name;
        if (!commands_.try_emplace(name, std::move(command)).second) {
            throw std::logic_error{"команда вже є: " + name};
        }
    }

    bool CommandRegistry::run(const Source& source, std::string_view line) const {
        const auto name = line.substr(0, line.find(' '));
        const auto found = commands_.find(std::string{name});
        if (found == commands_.end()) {
            return false;
        }
        const Reader reader{line.substr(name.size())};
        std::string problem;
        std::size_t furthest = 0;
        for (const auto& overload : found->second.overloads) {
            Arguments arguments;
            try {
                parse(overload, reader, arguments);
            } catch (const CommandError& e) {
                if (problem.empty() || arguments.size() > furthest) {
                    problem = e.what();
                    furthest = arguments.size();
                }
                continue;
            }
            try {
                overload.run(source, arguments);
            } catch (const CommandError& e) {
                source.reply(std::string{"§c"} + e.what());
            }
            return true;
        }
        source.reply("§c" + problem + usage(found->second));
        return true;
    }
}  // namespace gc::command