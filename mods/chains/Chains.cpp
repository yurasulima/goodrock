#include <cmath>
#include <goodrock/Mod.hpp>
#include <string>
#include <string_view>
#include <vector>

namespace mod {
    namespace {
        class Chains final : public goodrock::Mod {
        public:
            void onEnable(goodrock::Server& server) override {
                server_ = &server;
                server.log("Мод Chain Climbing (Лазіння по ланцюгах) успішно увімкнено!");

                server.addCommand("chains", [](goodrock::Player& player, std::string_view) {
                    player.send("§6[Chain Climbing]§r Інструкція з лазіння по ланцюгах:");
                    player.send("§e- Вертикальний ланцюг:§r дивіться вгору (pitch < -15°), щоб підніматися, або вниз (pitch > 15°), щоб спускатися. Затисніть Shift, щоб зафіксуватись.");
                    player.send("§e- Горизонтальний ланцюг:§r проходьте під ним або затискайте Shift, щоб зачепитися та висіти (рукохід).");
                });
            }

            void onTick() override {
                if (!server_) {
                    return;
                }

                for (auto& ref : server_->players()) {
                    auto& player = ref.get();
                    handlePlayerClimbing(player);
                }
            }

        private:
            goodrock::Server* server_ = nullptr;

            static bool isChain(std::string_view name) {
                return name.find("chain") != std::string_view::npos;
            }

            void handlePlayerClimbing(goodrock::Player& player) {
                const auto pos = player.exactPosition();

                const int px = static_cast<int>(std::floor(pos.x));
                const int py = static_cast<int>(std::floor(pos.y));
                const int pz = static_cast<int>(std::floor(pos.z));
                const int bodyY = static_cast<int>(std::floor(pos.y + 1.0f));
                const int headY = static_cast<int>(std::floor(pos.y + 1.6f));
                const int overheadY = static_cast<int>(std::floor(pos.y + 1.8f));

                const goodrock::Position feetPos{px, py, pz};
                const goodrock::Position bodyPos{px, bodyY, pz};
                const goodrock::Position headPos{px, headY, pz};
                const goodrock::Position overheadPos{px, overheadY, pz};

                const std::string_view feetBlock = server_->blockAt(feetPos);
                const std::string_view bodyBlock = server_->blockAt(bodyPos);
                const std::string_view headBlock = server_->blockAt(headPos);
                const std::string_view overheadBlock = server_->blockAt(overheadPos);

                const bool touchingFeetChain = isChain(feetBlock);
                const bool touchingBodyChain = isChain(bodyBlock);
                const bool touchingHeadChain = isChain(headBlock);
                const bool touchingOverheadChain = isChain(overheadBlock);

                if (!touchingFeetChain && !touchingBodyChain && !touchingHeadChain && !touchingOverheadChain) {
                    return;
                }

                goodrock::Position chainPos = touchingBodyChain ? bodyPos : (touchingFeetChain ? feetPos : (touchingHeadChain ? headPos : overheadPos));
                const std::string axis = server_->blockProperty(chainPos, "pillar_axis");
                const bool isVertical = (axis == "y" || axis.empty());
                const bool isHorizontal = (axis == "x" || axis == "z");

                // Гравець на ланцюгу: скидаємо падіння, щоб запобігти шкоді від падіння
                player.resetFall();

                const float pitch = player.pitch();
                const bool sneak = player.isSneaking();

                if (isVertical) {
                    if (sneak) {
                        // При затиснутому Shift (скрад)
                        if (pitch < -20.f) {
                            // Повільний підйом
                            const float newY = pos.y + 0.10f;
                            player.setPosition({pos.x, newY, pos.z});
                        } else if (pitch > 20.f) {
                            // Повільний спуск
                            const float newY = pos.y - 0.10f;
                            player.setPosition({pos.x, newY, pos.z});
                        }
                    } else if (pitch < -15.f) {
                        // Дивиться вгору — піднімаємося по вертикальному ланцюгу
                        const float newY = pos.y + 0.14f;
                        const goodrock::Position checkPos{px, static_cast<int>(std::floor(newY + 1.8f)), pz};
                        if (server_->blockAt(checkPos).empty() || isChain(server_->blockAt(checkPos))) {
                            player.setPosition({pos.x, newY, pos.z});
                        }
                    } else if (pitch > 15.f) {
                        // Дивиться вниз — спускаємося по вертикальному ланцюгу
                        const float newY = pos.y - 0.14f;
                        const goodrock::Position checkPos{px, static_cast<int>(std::floor(newY)), pz};
                        if (server_->blockAt(checkPos).empty() || isChain(server_->blockAt(checkPos))) {
                            player.setPosition({pos.x, newY, pos.z});
                        }
                    }
                } else if (isHorizontal) {
                    if (sneak) {
                        // Рукохід: висіння під горизонтальним ланцюгом при затиснутому Shift
                        const float targetY = static_cast<float>(chainPos.y) - 1.2f;
                        if (std::abs(pos.y - targetY) > 0.15f) {
                            player.setPosition({pos.x, targetY, pos.z});
                        }
                    }
                }
            }
        };
    }  // namespace
}  // namespace mod

GOODROCK_MOD(mod::Chains)
