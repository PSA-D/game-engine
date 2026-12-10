#include "core/CompositionRoot.h"

#include "core/EngineConfig.h"
#include "platform/IWindow.h"
#include "subsystems/physics/NullPhysicsWorld.h"
#include "subsystems/physics/PhysicsTypes.h"
#include "utils/Size.h"

#include <catch2/catch_test_macros.hpp>
#include <stdexcept>

namespace engine::core
{
    TEST_CASE("makeWindowConfig neemt alle vensterinstellingen over uit de EngineConfig", "[unit][core]")
    {
        EngineConfig config;
        config.appName = "Dungeon Crawler";
        config.windowSize = {800, 600};
        config.fullscreen = true;
        config.resizable = false;
        config.vsync = false;

        const platform::WindowConfig windowConfig = makeWindowConfig(config);

        CHECK(windowConfig.title == "Dungeon Crawler");
        CHECK(windowConfig.size == Size{800, 600});
        CHECK(windowConfig.fullscreen);
        CHECK_FALSE(windowConfig.resizable);
        CHECK_FALSE(windowConfig.vsync);
    }

    TEST_CASE("makeWindowConfig gebruikt de standaardwaarden van een lege EngineConfig", "[unit][core]")
    {
        const platform::WindowConfig windowConfig = makeWindowConfig(EngineConfig{});

        CHECK(windowConfig.title == "Game");
        CHECK(windowConfig.size == Size{1280, 720});
        CHECK_FALSE(windowConfig.fullscreen);
        CHECK(windowConfig.resizable);
        CHECK(windowConfig.vsync);
    }

    TEST_CASE("createPlatformFactory(Headless) maakt een venster met titel en size uit de config", "[unit][core]")
    {
        EngineConfig config;
        config.appName = "Headless";
        config.windowSize = {640, 480};

        const auto factory = createPlatformFactory(PlatformBackend::Headless);
        REQUIRE(factory != nullptr);

        const auto window = factory->createWindow(makeWindowConfig(config));
        REQUIRE(window != nullptr);

        CHECK(window->getTitle() == "Headless");
        CHECK(window->getSize() == Size{640, 480});
    }

    TEST_CASE("createPhysicsWorld(None) geeft een NullPhysicsWorld met de zwaartekracht uit de config",
              "[unit][core][physics]")
    {
        EngineConfig config;
        config.physicsBackend = PhysicsBackend::None;
        config.physicsGravity = {0.0F, 20.0F};

        const auto world = createPhysicsWorld(config);

        REQUIRE(world != nullptr);
        CHECK(dynamic_cast<const subsystems::NullPhysicsWorld*>(world.get()) != nullptr);
        CHECK(world->getGravity() == Vector2{0.0F, 20.0F});
    }

    TEST_CASE("createPhysicsWorld(Box2D) geeft een world die echt rekent", "[unit][core][physics]")
    {
        EngineConfig config;
        config.physicsBackend = PhysicsBackend::Box2D;
        config.physicsGravity = {0.0F, 10.0F};

        const auto world = createPhysicsWorld(config);
        REQUIRE(world != nullptr);
        CHECK(dynamic_cast<const subsystems::NullPhysicsWorld*>(world.get()) == nullptr);
        CHECK(world->getGravity() == Vector2{0.0F, 10.0F});

        // Een dynamic body valt: dat kan alleen als er echt gerekend wordt.
        const subsystems::BodyHandle body = world->createBody(subsystems::BodyDesc{});
        subsystems::ShapeDesc circle;
        circle.type = subsystems::ShapeType::Circle;
        circle.radius = 0.5F;
        static_cast<void>(world->addShape(body, circle));
        world->step(1.0F / 60.0F);

        CHECK(world->getBodyState(body).position.y > 0.0F);
    }

    TEST_CASE("createPhysicsWorld(Box2D) weigert ongeldige instellingen", "[unit][core][physics]")
    {
        EngineConfig config;
        config.physicsBackend = PhysicsBackend::Box2D;
        config.physicsSubsteps = 0;

        CHECK_THROWS_AS(createPhysicsWorld(config), std::invalid_argument);
    }
} // namespace engine::core
