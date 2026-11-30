#include "core/Engine.h"
#include "core/EngineConfig.h"
#include "facades/Persistence.h"

#include <cstdlib>
#include <exception>
#include <iostream>

namespace
{
    constexpr engine::Size windowSize{1280, 720};
    constexpr const char* SAVE_SLOT = "demo";
} // namespace

auto main() -> int
{
    try
    {
        engine::EngineConfig config;
        config.appName = "Dungeon Crawler";
        config.windowSize = windowSize;

        engine::Engine game{config};

        // Demo persistence: award 100 gold every launch.
        auto save = engine::Persistence::loadGame(SAVE_SLOT)
            .value_or(engine::DataNode::makeObject());

        const auto gold =
            save.get("gold")
                ? save.get("gold")->tryInt().value_or(0)
                : 0;

        save.set("gold", engine::DataNode(gold + 100));
        engine::Persistence::saveGame(SAVE_SLOT, save);

        std::cout << "Player has " << gold + 100 << " gold.\n";

        game.run();
    }
    catch (const std::exception& e)
    {
        std::cerr << "Fatal: " << e.what() << '\n';
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}