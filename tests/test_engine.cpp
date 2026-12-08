#include "core/Engine.h"
#include "core/EngineConfig.h"
#include "facades/AssetsFacade.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <vector>

namespace engine
{
    TEST_CASE("Engine met Headless-backend wordt aangemaakt en weer opgeruimd", "[unit][engine]")
    {
        EngineConfig config;
        config.appName = "Test";
        config.platformBackend = PlatformBackend::Headless;

        CHECK_NOTHROW(Engine{config});
    }

    TEST_CASE("Engine maakt texturehandles beschikbaar via de AssetsFacade", "[unit][engine]")
    {
        EngineConfig config;
        config.platformBackend = PlatformBackend::Headless;

        Engine game{config};
        const TextureData image{2, 3, std::vector<std::uint8_t>(24, 255)};

        const TextureHandle texture = AssetsFacade::createTexture(image);

        CHECK(AssetsFacade::isAlive(texture));
    }

    TEST_CASE("EngineConfig heeft standaard een framerate-limiet van 60", "[unit][engine]")
    {
        const EngineConfig config;

        CHECK(config.targetFrameRate == 60);
    }
} // namespace engine
