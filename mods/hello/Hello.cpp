#include <goodrock/Mod.hpp>

class Hello final : public goodrock::Mod {
public:
    void onEnable(goodrock::Server& server) override {
        server.log("привіт із мода!");
    }
};

GOODROCK_MOD(Hello)