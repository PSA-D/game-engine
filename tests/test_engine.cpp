#include "core/Engine.h"
#include "core/EngineConfig.h"
#include "facades/AssetsFacade.h"
#include "facades/Physics.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <stdexcept>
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

    TEST_CASE("EngineConfig gebruikt standaard Box2D met een physics-tijdstap van 1/60 s", "[unit][engine]")
    {
        const EngineConfig config;

        CHECK(config.physicsBackend == PhysicsBackend::Box2D);
        CHECK(config.physicsTimeStep == 1.0F / 60.0F);
        CHECK(config.physicsGravity == Vector2{0.0F, 9.81F});
        CHECK(config.physicsSubsteps == 4);
    }

    TEST_CASE("Engine start met de Box2D-backend", "[unit][engine][physics]")
    {
        EngineConfig config;
        config.appName = "Test";
        config.platformBackend = PlatformBackend::Headless;
        config.physicsBackend = PhysicsBackend::Box2D;

        CHECK_NOTHROW(Engine{config});
    }

    TEST_CASE("Engine start zonder physics-backend", "[unit][engine][physics]")
    {
        EngineConfig config;
        config.appName = "Test";
        config.platformBackend = PlatformBackend::Headless;
        config.physicsBackend = PhysicsBackend::None;

        CHECK_NOTHROW(Engine{config});
    }

    TEST_CASE("De Physics-facade werkt zolang de Engine bestaat", "[unit][engine][physics]")
    {
        EngineConfig config;
        config.appName = "Test";
        config.platformBackend = PlatformBackend::Headless;

        {
            Engine engine{config};
            // Gekoppeld: geen exception. Er is nog geen actieve scene, dus er valt niets te raken.
            CHECK_NOTHROW(Physics::raycast({0.0F, 0.0F}, {1.0F, 0.0F}, 10.0F));
            CHECK_FALSE(Physics::raycast({0.0F, 0.0F}, {1.0F, 0.0F}, 10.0F).has_value());
        }

        CHECK_THROWS_AS(Physics::raycast({0.0F, 0.0F}, {1.0F, 0.0F}, 10.0F), std::logic_error);
    }

    TEST_CASE("Engine met een ongeldige physics-tijdstap weigert te starten", "[unit][engine][physics]")
    {
        EngineConfig config;
        config.appName = "Test";
        config.platformBackend = PlatformBackend::Headless;
        config.physicsTimeStep = 0.0F;

        CHECK_THROWS(Engine{config});
    }
} // namespace engine
