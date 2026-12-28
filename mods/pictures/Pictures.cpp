#include <cstdint>
#include <filesystem>
#include <goodrock/Mod.hpp>
#include <string>
#include <vector>

namespace mod {
    namespace {
        // Приклад: картинки на мапах. Кожен PNG чи JPEG із папки pictures поруч із сервером стає мапою,
        // а команда /picture назва дає її гравцеві
        class Pictures final : public goodrock::Mod {
        public:
            void onEnable(goodrock::Server& server) override {
                server.setMap("pictures:rainbow", rainbow());
                loadFolder(server, "pictures");

                server.addCommand("picture", [](goodrock::Player& player, std::string_view name) {
                    if (!player.giveMap("pictures:" + std::string{name})) {
                        player.send("Немає такої картинки або місця в інвентарі. Спробуй /picture rainbow");
                    }
                });
            }

        private:
            static void loadFolder(goodrock::Server& server, const std::filesystem::path& folder) {
                std::error_code missing;  // папки може не бути: тоді просто нічого не завантажимо
                for (const auto& file : std::filesystem::directory_iterator{folder, missing}) {
                    server.loadMap("pictures:" + utf8(file.path().stem()), utf8(file.path()));
                }
            }

            static std::string utf8(const std::filesystem::path& path) {
                const auto text = path.u8string();
                return {text.begin(), text.end()};
            }

            // картинка, намальована кодом: зліва направо росте червоний, згори вниз зелений
            static std::vector<goodrock::Color> rainbow() {
                std::vector<goodrock::Color> pixels;
                for (int y = 0; y < goodrock::MAP_SIZE; ++y) {
                    for (int x = 0; x < goodrock::MAP_SIZE; ++x) {
                        pixels.push_back({.red = static_cast<std::uint8_t>(x * 2),
                                          .green = static_cast<std::uint8_t>(y * 2),
                                          .blue = 128});
                    }
                }
                return pixels;
            }
        };
    }  // namespace
}  // namespace mod

GOODROCK_MOD(mod::Pictures)
