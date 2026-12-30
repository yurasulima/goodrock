// Відповіді на /os: окремі сторінки, щоб кожна влізла в чат
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <format>
#include <string>
#include <string_view>
#include <thread>

#include "Server.hpp"
#include "entity/Components.hpp"
#include "protocol/packets/TextPacket.hpp"

namespace gc::server {
    namespace {
        double megabytes(std::uint64_t bytes) {
            return static_cast<double>(bytes) / (1024 * 1024);
        }

        double percent(std::size_t part, std::size_t whole) {
            return whole == 0 ? 0 : static_cast<double>(part) * 100 / static_cast<double>(whole);
        }

        std::string phases(const TickTimes& t) {
            return std::format("гравці {:.2f}, світ {:.2f}, видимість {:.2f}, мережа {:.2f}, запис {:.2f}, замок {:.2f}",
                               t.sessions, t.world, t.replication, t.network, t.saving, t.lock);
        }

        // чим зайняті потоки з такою назвою
        std::string_view purposeOf(std::string_view name) {
            if (name == "tick") {
                return " (гра)";
            }
            if (name == "parallel") {
                return " (допомагають тіку)";
            }
            if (name == "background") {
                return " (чанки й запис на диск)";
            }
            if (name == "main") {
                return " (вхід нових гравців)";
            }
            if (name.starts_with("RTC")) {
                return " (з'єднання з гравцями)";
            }
            return "";
        }
    }  // namespace

    void Server::sendStatus(Session& session, StatusPage page) const {
        std::string text;
        switch (page) {
            case StatusPage::SUMMARY:
                text = summaryText();
                break;
            case StatusPage::MEMORY:
                text = memoryText();
                break;
            case StatusPage::CHUNKS:
                text = chunksText();
                break;
            case StatusPage::THREADS:
                text = threadsText();
                break;
        }
        session.sendPacket(protocol::SystemTextPacket{text});
    }

    std::string Server::summaryText() const {
        const auto now = std::chrono::steady_clock::now();
        const auto minutes = std::chrono::duration_cast<std::chrono::minutes>(now - startedAt_).count();
        const auto ticks = tickStats_.summary();
        const auto worstAgo = std::chrono::duration_cast<std::chrono::seconds>(now - ticks.worst.start).count();
        const auto usage = core::processUsage();
        const auto& registry = world_.registry();

        std::string text = std::format("§eСервер працює {} год {} хв§r\n", minutes / 60, minutes % 60);
        text += std::format("TPS: {:.1f} із 20\n", ticks.perSecond);
        text += std::format("Тік: {:.2f} мс у середньому, p99 {:.2f}, межа 50\n", ticks.average.total(), ticks.p99);
        text += std::format("§7  {}§r\n", phases(ticks.average));
        text += std::format("Найгірший за хвилину: {:.2f} мс, {} с тому\n", ticks.worst.total(), worstAgo);
        text += std::format("§7  {}§r\n", phases(ticks.worst));
        text += std::format("Процесор: {:.1f}%\n", cpu_.load());
        text += std::format("ОЗП: {:.0f} МБ, найбільше було {:.0f} МБ\n", megabytes(usage.memory),
                            megabytes(usage.peakMemory));
        text += std::format("Чанків: {}, ще вантажиться {}\n", world_.blocks().size(), loader_.pending());
        text += std::format("Гравців: {}, мобів: {}, предметів на землі: {}\n", players_.size(),
                            registry.view<const entity::Wander>().size(),
                            registry.view<const entity::DroppedItem>().size());
        text += "§7Докладніше: /os ram, /os chunks, /os threads";
        return text;
    }

    std::string Server::memoryText() const {
        const auto process = core::processUsage();
        const auto computer = core::systemMemory();
        const auto chunks = world_.blocks().usage().memory;
        const auto packets = chunkCache_.memory();
        const auto store = store_->usage();
        const auto known = chunks + packets + store.memory();
        const auto rest = process.privateMemory - std::min(process.privateMemory, known);

        std::string text = "§eОперативна пам'ять§r\n";
        text += std::format("Зайнято: {:.0f} МБ, найбільше було {:.0f} МБ\n", megabytes(process.memory),
                            megabytes(process.peakMemory));
        text += std::format("Виділено для себе: {:.0f} МБ\n", megabytes(process.privateMemory));
        text += "§7З них приблизно:§r\n";
        text += std::format("  чанки: {:.1f} МБ\n", megabytes(chunks));
        text += std::format("  готові пакети спавну: {:.1f} МБ\n", megabytes(packets));
        text += std::format("  база: {:.1f} МБ §7(незаписане {:.1f}, кеш {:.1f}, індекси {:.1f})§r\n",
                            megabytes(store.memory()), megabytes(store.unwritten), megabytes(store.cache),
                            megabytes(store.indexes));
        text += std::format("  решта: {:.0f} МБ\n", megabytes(rest));
        text += std::format("На комп'ютері вільно {:.0f} МБ із {:.0f}", megabytes(computer.available),
                            megabytes(computer.total));
        return text;
    }

    std::string Server::chunksText() const {
        const auto usage = world_.blocks().usage();
        const auto count = world_.blocks().size();
        std::size_t unsent = 0;
        for (const auto& [session, link] : players_) {
            unsent += link.wanted.size();
        }

        std::string text = "§eЧанки§r\n";
        text += std::format("У пам'яті: {}, разом {:.1f} МБ, по {:.0f} КБ кожен\n", count, megabytes(usage.memory),
                            count == 0 ? 0. : static_cast<double>(usage.memory) / 1024 / static_cast<double>(count));
        text += std::format("Вантажаться: {}, гравці ще чекають: {}\n", loader_.pending(), unsent);
        text += std::format("Змінені й не збережені: {}, пишуться зараз: {}\n", usage.modified, usage.saving);
        text += std::format("Кубів 16x16x16: {}, з них\n", usage.cubes);
        text += std::format("  з одного блока: {} ({:.0f}%)\n", usage.uniform, percent(usage.uniform, usage.cubes));
        text += std::format("  з другим шаром для води: {}\n", usage.liquids);
        text += std::format("  з випадковими тіками: {}\n", usage.randomTicks);
        text += std::format("Скринь, печей, рамок і табличок: {}\n", usage.entities);
        text += std::format("База на диску: {:.1f} МБ", megabytes(store_->usage().disk));
        return text;
    }

    std::string Server::threadsText() const {
        const auto groups = threads_.groups();
        if (groups.empty()) {
            return "§eПотоки§r\nЩе рахую, спитай за 5 секунд";
        }
        std::size_t count = 0;
        for (const auto& group : groups) {
            count += group.count;
        }
        std::string text =
                std::format("§eПотоків: {}, ядер у процесорі: {}§r\n", count, std::thread::hardware_concurrency());
        text += "§7Навантаження за 5 секунд, 100% це одне повне ядро§r";
        for (const auto& group : groups) {
            const std::string_view name = group.name.empty() ? "без назви" : std::string_view{group.name};
            text += std::format("\n{}{}: {} шт., {:.1f}%", name, purposeOf(name), group.count, group.load);
        }
        return text;
    }
}  // namespace gc::server
