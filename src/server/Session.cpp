#include "Session.hpp"

#include <spdlog/spdlog.h>
#include "protocol/BatchCodec.hpp"
#include <utility>

namespace gc::server {

    void Session::push(std::vector<std::byte> batch) {
        std::lock_guard lock{mutex_};
        incoming_.push_back(std::move(batch));
    }

    void Session::setSender(Sender sender) {
        std::lock_guard lock{mutex_};
        sender_ = std::move(sender);
    }

    void Session::send(const std::vector<std::byte>& data) {

        Sender sender;
        {
            std::lock_guard lock{mutex_};
            sender = sender_;  // копія під замком
        }
        if (sender) {
            sender(data);      // виклик уже без замка
        }

    }

    void Session::sendPacket(std::uint32_t id, std::span<const std::uint8_t> body) {
        send(gc::protocol::encode(id, body));
    }

    void Session::tick() {
        std::vector<std::vector<std::byte>> batches;
        {
            std::lock_guard lock{mutex_};
            batches.swap(incoming_);
        }

        for (const auto& batch : batches) {
            spdlog::info("Batch size: {}", batch.size());
        }
    }

}  // namespace gc::server