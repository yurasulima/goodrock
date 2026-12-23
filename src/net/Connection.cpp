#include "Connection.hpp"

#include <spdlog/spdlog.h>

#include <chrono>
#include <cstddef>
#include <future>
#include <stdexcept>
#include <utility>
#include <variant>

#include "protocol/BatchCodec.hpp"
#include "protocol/Constants.hpp"
#include "protocol/packets/NetworkSettingsPacket.hpp"

namespace gc::net {
    namespace {

        std::string removeIdentity(std::string sdp) {
            if (const auto pos = sdp.find("a=identity:"); pos != std::string::npos) {
                const auto end = sdp.find('\n', pos);
                sdp.erase(pos, end == std::string::npos ? end : end - pos + 1);
            }
            return sdp;
        }

        void sendNetworkSettings(rtc::DataChannel& channel) {
            const protocol::NetworkSettingsPacket packet;
            protocol::BinaryWriter writer;
            packet.write(writer);
            channel.send(protocol::encodeInitial(std::to_underlying(packet.id()), writer.data()));
        }

    }  // namespace

    Connection::Connection() : peer_{std::make_shared<rtc::PeerConnection>(rtc::Configuration{})} {}

    Connection::~Connection() {
        peer_->close();
    }

    std::string Connection::answer(const std::string& offer) {
        auto gathered = std::make_shared<std::promise<void>>();
        auto done = gathered->get_future();

        peer_->onGatheringStateChange([gathered](rtc::PeerConnection::GatheringState state) {
            if (state == rtc::PeerConnection::GatheringState::Complete) {
                gathered->set_value();
            }
        });

        // лямбди тримають session, а не Connection, щоб не було циклу
        peer_->onStateChange([session = session_](rtc::PeerConnection::State state) {
            using enum rtc::PeerConnection::State;
            if (state == Failed || state == Closed) {
                session->close();
            }
        });

        peer_->onDataChannel([weak = weak_from_this()](std::shared_ptr<rtc::DataChannel> channel) {
            if (const auto self = weak.lock()) {
                self->addChannel(std::move(channel));
            }
        });

        // libdatachannel сам створює answer
        peer_->setRemoteDescription(rtc::Description{removeIdentity(offer), "offer"});

        if (done.wait_for(std::chrono::seconds{5}) != std::future_status::ready) {
            throw std::runtime_error("ICE gathering timeout");
        }

        return std::string(peer_->localDescription().value());
    }

    void Connection::addChannel(std::shared_ptr<rtc::DataChannel> channel) {
        spdlog::info("data channel: {}", channel->label());
        const std::weak_ptr<rtc::DataChannel> weak = channel;

        channel->onClosed([session = session_] { session->close(); });

        channel->onMessage([weak, session = session_, compressed = false,
                            buffer = rtc::binary{}](rtc::message_variant message) mutable {
            const auto* data = std::get_if<rtc::binary>(&message);
            if (!data || data->empty()) {
                return;
            }

            // перший байт: скільки фрагментів ще буде
            buffer.insert(buffer.end(), data->begin() + 1, data->end());
            if (buffer.size() > protocol::MAX_BATCH) {
                buffer.clear();
                return;
            }
            if (data->front() != std::byte{0}) {
                return;
            }

            if (compressed) {
                session->push(std::move(buffer));
            } else if (protocol::isNetworkSettingsRequest(buffer)) {
                if (const auto ch = weak.lock()) {
                    sendNetworkSettings(*ch);
                    compressed = true;
                    session->setSender([weak](const std::vector<std::byte>& bytes) {
                        if (const auto c = weak.lock()) {
                            c->send(bytes);
                        }
                    });
                }
            }
            buffer.clear();
        });

        std::lock_guard lock{mutex_};
        channels_.push_back(std::move(channel));
    }

}  // namespace gc::net
