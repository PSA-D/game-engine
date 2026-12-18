// Laag: INTEGRATIE (binnen de engine). GameLoop + EngineLoopPhases + echte subsystemen, met een FakeClock.
// Een BehaviourScript in een actieve scene meet wat de gameplay elk frame te zien krijgt:
// klok → Time (per kanaal) → EngineLoopPhases → scripts.
// Elk frame duurt 1/64 s, zodat alle getallen exact in een float passen.

#include "core/EngineLoopPhases.h"

#include "core/ComponentRegistry.h"

#include "FakeClock.h"
#include "TimeTestAccess.h"
#include "backends/null/NullRenderer.h"
#include "core/GameLoop.h"
#include "facades/Time.h"
#include "platform/IImageLoader.h"
#include "platform/IPlatformPaths.h"
#include "platform/headless/HeadlessInputSource.h"
#include "platform/headless/HeadlessPlatformFactory.h"
#include "runtime/BehaviourScript.h"
#include "runtime/EventBus.h"
#include "runtime/GameObject.h"
#include "runtime/Level.h"
#include "runtime/Region.h"
#include "runtime/Scene.h"
#include "runtime/SceneManager.h"
#include "subsystems/ai/AISubsystem.h"
#include "subsystems/animation/AnimationSubsystem.h"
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
#include <chrono>
#include <memory>
#include <vector>

namespace engine
{
    namespace
    {
        constexpr std::chrono::microseconds frameDuration{15625}; // 1/64 s
        constexpr float frameSeconds{0.015625F};
        constexpr int framesPerSecond{64};

        // Wat een script per frame ziet. De lijsten zijn van de test; het script schrijft erin.
        struct Measurements
        {
            std::vector<float> gameplayDeltaTimes;
            std::vector<float> audioDeltaTimes;
        };

        class MeasuringBehaviour final : public BehaviourScript
        {
        public:
            MeasuringBehaviour(GameObject& owner, Measurements& measurements)
                : BehaviourScript(owner)
                , measurements(measurements)
            {
            }

            void onUpdate() override
            {
                measurements.gameplayDeltaTimes.push_back(Time::getDeltaTime());
                measurements.audioDeltaTimes.push_back(Time::getDeltaTime(TimeChannel::Audio));
            }

        private:
            Measurements& measurements;
        };

        // Alle subsystemen zoals in EngineImpl, met een nepklok en zonder framerate-limiet.
        struct TestEngine
        {
            Measurements measurements;

            EventBus eventBus;
            SceneManager sceneManager{eventBus};
            platform::HeadlessPlatformFactory factory;
            std::unique_ptr<platform::IWindow> window{factory.createWindow(platform::WindowConfig{})};
            backends::NullRenderer renderer;
            std::unique_ptr<platform::IImageLoader> imageLoader{factory.createImageLoader()};
            std::unique_ptr<platform::IPlatformPaths> paths{factory.createPlatformPaths()};
            subsystems::assets::AssetManager assets{renderer, *imageLoader, *paths};
            platform::HeadlessInputSource inputSource;
            subsystems::InputSubsystem input{inputSource};
            subsystems::PhysicsSubsystem physics;
            subsystems::AnimationSubsystem animation;
            subsystems::AudioSubsystem audio;
            subsystems::RenderSubsystem render{renderer, assets};
            subsystems::AISubsystem ai;
            subsystems::UISubsystem ui;
            subsystems::DebugSubsystem debug{std::make_unique<subsystems::NullDebugUi>(), input};
            ComponentRegistry componentRegistry;
            subsystems::PersistenceSubsystem persistence{std::make_unique<subsystems::JsonSaveStrategy>(), *paths,
                                                         componentRegistry};
            subsystems::LevelEditor editor{sceneManager, input, persistence};

            EngineLoopPhases phases{sceneManager, input, physics, animation, audio, render, ai, ui, debug, editor};
            test::FakeClock clock{frameDuration};
            GameLoop loop{phases, clock, 0};

            // Een actieve scene met één object dat meet.
            void addMeasuringScene()
            {
                Scene& scene = sceneManager.createScene("Test");
                Level& level = scene.createLevel("Level");
                Region& region = level.createRegion("Region");
                level.activateRegion(region);
                scene.activateLevel(level);
                sceneManager.activateScene(scene);

                GameObject& object = scene.createGameObject("Meter");
                object.addComponent<MeasuringBehaviour>(measurements);
            }
        };
    } // namespace

    TEST_CASE("EngineLoopPhases: scripts in de actieve scene draaien elk frame", "[integration][core]")
    {
        TimeTestAccess::reset();
        TestEngine engine;
        engine.addMeasuringScene();

        engine.loop.run(framesPerSecond);

        CHECK(engine.measurements.gameplayDeltaTimes.size() == 64);
        CHECK(Time::getTime() == 1.0F);
    }

    TEST_CASE("EngineLoopPhases: bij slow motion krijgen de scripts een kleinere deltaTime", "[integration][core]")
    {
        TimeTestAccess::reset();
        Time::setTimeScale(0.5F);
        TestEngine engine;
        engine.addMeasuringScene();

        engine.loop.run(framesPerSecond);

        for (const float deltaTime : engine.measurements.gameplayDeltaTimes)
            CHECK(deltaTime == frameSeconds * 0.5F);
        CHECK(Time::getTime() == 0.5F);         // een halve seconde speltijd
        CHECK(Time::getUnscaledTime() == 1.0F); // in een hele seconde echte tijd

        TimeTestAccess::reset();
    }

    TEST_CASE("EngineLoopPhases: bij pauze draaien de scripts door met deltaTime 0", "[integration][core]")
    {
        TimeTestAccess::reset();
        Time::setTimeScale(0.0F);
        TestEngine engine;
        engine.addMeasuringScene();

        engine.loop.run(10);

        REQUIRE(engine.measurements.gameplayDeltaTimes.size() == 10);
        for (const float deltaTime : engine.measurements.gameplayDeltaTimes)
            CHECK(deltaTime == 0.0F);
        CHECK(engine.loop.getFrameCount() == 10);

        TimeTestAccess::reset();
    }

    TEST_CASE("EngineLoopPhases: gameplay in slow motion terwijl audio op normale snelheid blijft",
              "[integration][core]")
    {
        TimeTestAccess::reset();
        Time::setTimeScale(0.25F);
        Time::setIgnoreTimeScale(TimeChannel::Audio, true);
        TestEngine engine;
        engine.addMeasuringScene();

        engine.loop.run(framesPerSecond);

        for (const float deltaTime : engine.measurements.gameplayDeltaTimes)
            CHECK(deltaTime == frameSeconds * 0.25F);
        for (const float deltaTime : engine.measurements.audioDeltaTimes)
            CHECK(deltaTime == frameSeconds);

        TimeTestAccess::reset();
    }

    TEST_CASE("EngineLoopPhases: zonder actieve scene draait de loop gewoon door", "[integration][core]")
    {
        TimeTestAccess::reset();
        TestEngine engine;

        engine.loop.run(10);

        CHECK(engine.measurements.gameplayDeltaTimes.empty());
        CHECK(engine.loop.getFrameCount() == 10);
    }
} // namespace engine
