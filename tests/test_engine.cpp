#include "core/Engine.h"
#include "core/EngineConfig.h"

#include <catch2/catch_test_macros.hpp>

namespace engine
{
    TEST_CASE("Engine met Headless-backend wordt aangemaakt en weer opgeruimd", "[unit][engine]")
    {
        EngineConfig config;
        config.appName = "Test";
        config.platformBackend = PlatformBackend::Headless;

        CHECK_NOTHROW(Engine{config});
    }

    TEST_CASE("EngineConfig heeft standaard een framerate-limiet van 60", "[unit][engine]")
    {
        const EngineConfig config;

        CHECK(config.targetFrameRate == 60);
    }

    TEST_CASE("EngineConfig heeft standaard geen physics-backend en een physics-tijdstap van 1/60 s", "[unit][engine]")
    {
        const EngineConfig config;

        CHECK(config.physicsBackend == PhysicsBackend::None);
        CHECK(config.physicsTimeStep == 1.0F / 60.0F);
    }

    TEST_CASE("Engine start zonder physics-backend", "[unit][engine][physics]")
    {
        EngineConfig config;
        config.appName = "Test";
        config.platformBackend = PlatformBackend::Headless;
        config.physicsBackend = PhysicsBackend::None;

        CHECK_NOTHROW(Engine{config});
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
