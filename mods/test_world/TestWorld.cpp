#include <goodrock/Mod.hpp>
#include <memory>

#include "TestGenerator.hpp"

namespace {
    // Світ, у якому видно, чого в ядрі ще немає.
    // Увімкнути: у server.json вказати "generator": "test" і нову папку світу, наприклад "world": "test_world"
    class TestWorld final : public goodrock::Mod {
    public:
        void onLoad(goodrock::Registry& registry) override {
            const auto generator = std::make_shared<const test_world::TestGenerator>(registry);
            registry.addGenerator("test", [this, generator](std::uint32_t) {
                isActive_ = true;
                return std::make_unique<test_world::TestGenerator>(*generator);
            });
        }

        void onEnable(goodrock::Server& server) override {
            if (isActive_) {  // у звичайному світі мод нічого не робить
                test_world::spawnMobs(server);
            }
        }

    private:
        bool isActive_ = false;  // чи створили світ із нашим генератором
    };
}  // namespace

GOODROCK_MOD(TestWorld)
