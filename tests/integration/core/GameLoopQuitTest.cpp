// Laag: INTEGRATIE. Een echte QuitEvent loopt van de input source via InputSubsystem en EngineLoopPhases
// naar de GameLoop, die daarop stopt.

#include "ScriptedInputSource.h"
#include "core/ComponentRegistry.h"
#include "core/EngineLoopPhases.h"
#include "core/GameLoop.h"
#include "core/SteadyClock.h"
#include "platform/Events.h"
#include "platform/IImageLoader.h"
#include "platform/IPlatformPaths.h"
#include "platform/IRenderer.h"
#include "platform/IWindow.h"
#include "platform/headless/HeadlessPlatformFactory.h"
#include "runtime/EventBus.h"
#include "runtime/SceneManager.h"
#include "subsystems/ai/AISubsystem.h"
#include "subsystems/animation/AnimationSubsystem.h"
#include "subsystems/assets/AssetManager.h"
#include "subsystems/audio/AudioSubsystem.h"
#include "subsystems/debug/DebugSubsystem.h"
#include "subsystems/debug/NullDebugUi.h"
#include "subsystems/editor/LevelEditor.h"
#include "subsystems/input/InputSubsystem.h"
#include "subsystems/persistence/JsonSaveStrategy.h"
#include "subsystems/persistence/PersistenceSubsystem.h"
#include "subsystems/physics/PhysicsSubsystem.h"
#include "subsystems/render/RenderSubsystem.h"
#include "subsystems/ui/UISubsystem.h"

#include <catch2/catch_test_macros.hpp>
#include <memory>

namespace engine
{
    namespace
    {
        struct EngineWithScriptedInput
        {
            test::ScriptedInputSource inputSource;

            EventBus eventBus;
            SceneManager sceneManager{eventBus};
            platform::HeadlessPlatformFactory factory;
            std::unique_ptr<platform::IWindow> window{factory.createWindow(platform::WindowConfig{})};
            std::unique_ptr<platform::IRenderer> renderer{factory.createRenderer(*window)};
            std::unique_ptr<platform::IImageLoader> imageLoader{factory.createImageLoader()};
            std::unique_ptr<platform::IPlatformPaths> paths{factory.createPlatformPaths()};
            subsystems::assets::AssetManager assets{*renderer, *imageLoader, *paths};
            subsystems::InputSubsystem input{inputSource};
            subsystems::PhysicsSubsystem physics;
            subsystems::AnimationSubsystem animation;
            subsystems::AudioSubsystem audio;
            subsystems::RenderSubsystem render{*renderer, assets};
            subsystems::AISubsystem ai;
            subsystems::UISubsystem ui;
            subsystems::DebugSubsystem debug{std::make_unique<subsystems::NullDebugUi>(), input};
            ComponentRegistry componentRegistry;
            subsystems::PersistenceSubsystem persistence{std::make_unique<subsystems::JsonSaveStrategy>(), *paths,
                                                         componentRegistry};
            subsystems::LevelEditor editor{sceneManager, input, persistence};

            EngineLoopPhases phases{sceneManager, input, physics, animation, audio, render, ai, ui, debug, editor};
            SteadyClock clock;
            GameLoop loop{phases, clock, 0};
        };
    } // namespace

    TEST_CASE("Een QuitEvent uit de input source stopt de GameLoop", "[integration][core][input]")
    {
        EngineWithScriptedInput engine;
        engine.inputSource.scheduleEvent(3, platform::QuitEvent{});

        engine.loop.run(); // zonder QuitEvent zou dit nooit stoppen

        CHECK(engine.loop.isQuitRequested());
        CHECK(engine.loop.getFrameCount() == 2); // frame 3 stopt na de input-fase
    }

    TEST_CASE("Een QuitEvent stopt ook run(N) voordat de N frames om zijn", "[integration][core][input]")
    {
        EngineWithScriptedInput engine;
        engine.inputSource.scheduleEvent(1, platform::QuitEvent{});

        engine.loop.run(100);

        CHECK(engine.loop.getFrameCount() == 0);
    }

    TEST_CASE("Zonder QuitEvent draait run(N) alle N frames", "[integration][core][input]")
    {
        EngineWithScriptedInput engine;

        engine.loop.run(5);

        CHECK_FALSE(engine.loop.isQuitRequested());
        CHECK(engine.loop.getFrameCount() == 5);
    }
} // namespace engine
