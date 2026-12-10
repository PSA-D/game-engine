// Laag: UNIT. GameLoop met testdubbels: SpyLoopPhases voor de fasen en FakeClock voor de tijd.
// Elk frame duurt in deze tests precies 1/64 s; dat getal past exact in een float.

#include "core/GameLoop.h"

#include "platform/IImageLoader.h"
#include "platform/IPlatformPaths.h"
#include "platform/IRenderer.h"
#include "platform/IWindow.h"
#include "platform/headless/HeadlessInputSource.h"
#include "platform/headless/HeadlessPlatformFactory.h"
#include "runtime/SceneManager.h"
#include "subsystems/ai/AISubsystem.h"
#include "subsystems/animation/AnimationSubsystem.h"
#include "subsystems/assets/AssetManager.h"
#include "subsystems/audio/AudioSubsystem.h"
#include "subsystems/debug/DebugSubsystem.h"
#include "subsystems/editor/LevelEditor.h"
#include "subsystems/input/InputSubsystem.h"
#include "subsystems/physics/PhysicsSubsystem.h"
#include "subsystems/render/RenderSubsystem.h"
#include "subsystems/ui/UISubsystem.h"
#include "FakeClock.h"
#include "SpyLoopPhases.h"
#include "TimeTestAccess.h"

#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <string>
#include <vector>

namespace engine
{
    TEST_CASE("GameLoop::run() stopt na requestQuit()", "[unit][core]")
    {
        EventBus eventBus;
        SceneManager sceneManager{eventBus};
        platform::HeadlessPlatformFactory factory;
        auto window = factory.createWindow(platform::WindowConfig{});
        auto renderer = factory.createRenderer(*window);
        auto imageLoader = factory.createImageLoader();
        auto paths = factory.createPlatformPaths();
        subsystems::assets::AssetManager assets{*renderer, *imageLoader, *paths};
        platform::HeadlessInputSource inputSource;
        subsystems::InputSubsystem input{inputSource};
        subsystems::PhysicsSubsystem physics;
        subsystems::AnimationSubsystem animation;
        subsystems::AudioSubsystem audio;
        subsystems::RenderSubsystem render{*renderer, assets};
        subsystems::AISubsystem ai;
        subsystems::UISubsystem ui;
        subsystems::DebugSubsystem debug;
        subsystems::LevelEditor editor;

        GameLoop loop{sceneManager, input, physics, animation, audio, render, ai, ui, debug, editor, 60};

        loop.requestQuit();
        loop.run(); // mag niet blijven hangen

        SUCCEED("run() keerde terug");
    namespace
    {
        constexpr std::chrono::microseconds frameDuration{15625}; // 1/64 s
        constexpr float frameSeconds{0.015625F};

        // 0 = geen framerate-limiet, zodat de tests niet echt wachten.
        constexpr int unlimited{0};

        struct LoopUnderTest
        {
            test::SpyLoopPhases phases;
            test::FakeClock clock{frameDuration};
            GameLoop loop{phases, clock, unlimited};
        };

        const std::vector<std::string> oneFrame{"input", "gameplay", "render", "present"};
    } // namespace

    // ── Volgorde van de fasen ───────────────────────────────────────────────

    TEST_CASE("GameLoop roept de fasen aan in de volgorde input, gameplay, render, present", "[unit][core]")
    {
        TimeTestAccess::reset();
        LoopUnderTest test;

        test.loop.run(1);

        CHECK(test.phases.calls == oneFrame);
    }

    TEST_CASE("GameLoop houdt de volgorde van de fasen elk frame vast", "[unit][core]")
    {
        TimeTestAccess::reset();
        LoopUnderTest test;

        test.loop.run(3);

        std::vector<std::string> expected;
        for (int frame = 0; frame < 3; ++frame)
            expected.insert(expected.end(), oneFrame.begin(), oneFrame.end());

        CHECK(test.phases.calls == expected);
    }

    // ── N frames ────────────────────────────────────────────────────────────

    TEST_CASE("GameLoop::run(N) draait precies N frames", "[unit][core]")
    {
        TimeTestAccess::reset();
        LoopUnderTest test;

        test.loop.run(5);

        CHECK(test.phases.count("present") == 5);
        CHECK(test.loop.getFrameCount() == 5);
        CHECK(Time::getFrameCount() == 5);
    }

    TEST_CASE("GameLoop::run(0) draait geen frames", "[unit][core]")
    {
        TimeTestAccess::reset();
        LoopUnderTest test;

        test.loop.run(0);

        CHECK(test.phases.calls.empty());
        CHECK(test.loop.getFrameCount() == 0);
    }

    // ── Quit ────────────────────────────────────────────────────────────────

    TEST_CASE("GameLoop stopt na een quit en voert de rest van dat frame niet meer uit", "[unit][core]")
    {
        TimeTestAccess::reset();
        LoopUnderTest test;
        test.phases.quitAtFrame = 3;

        test.loop.run(10);

        CHECK(test.phases.count("input") == 3);
        CHECK(test.phases.count("gameplay") == 2);
        CHECK(test.phases.count("render") == 2);
        CHECK(test.phases.count("present") == 2);
        CHECK(test.phases.calls.back() == "input");
        CHECK(test.loop.isQuitRequested());
        CHECK(test.loop.getFrameCount() == 2);
    }

    TEST_CASE("GameLoop::run() zonder limiet keert terug na een quit uit de input", "[unit][core]")
    {
        TimeTestAccess::reset();
        LoopUnderTest test;
        test.phases.quitAtFrame = 4;

        test.loop.run(); // mag niet blijven hangen

        CHECK(test.phases.count("present") == 3);
    }

    TEST_CASE("GameLoop::run() stopt meteen na requestQuit()", "[unit][core]")
    {
        TimeTestAccess::reset();
        LoopUnderTest test;

        test.loop.requestQuit();
        test.loop.run();

        CHECK(test.phases.calls.empty());
    }

    // ── Tijdschaal ──────────────────────────────────────────────────────────

    TEST_CASE("GameLoop met timeScale 1 geeft de gameplay de echte frametijd", "[unit][core]")
    {
        TimeTestAccess::reset();
        LoopUnderTest test;

        test.loop.run(2);

        REQUIRE(test.phases.gameplayDeltaTimes.size() == 2);
        CHECK(test.phases.gameplayDeltaTimes[0] == frameSeconds);
        CHECK(test.phases.gameplayDeltaTimes[1] == frameSeconds);
    }

    TEST_CASE("GameLoop met timeScale 0 geeft de gameplay deltaTime 0, maar rendert gewoon door", "[unit][core]")
    {
        TimeTestAccess::reset();
        Time::setTimeScale(0.0F);
        LoopUnderTest test;

        test.loop.run(3);

        for (const float deltaTime : test.phases.gameplayDeltaTimes)
            CHECK(deltaTime == 0.0F);
        for (const float unscaled : test.phases.gameplayUnscaledDeltaTimes)
            CHECK(unscaled == frameSeconds);

        CHECK(test.phases.count("render") == 3);
        CHECK(test.phases.count("present") == 3);

        TimeTestAccess::reset();
    }

    TEST_CASE("GameLoop met timeScale 2 geeft de gameplay twee keer de frametijd", "[unit][core]")
    {
        TimeTestAccess::reset();
        Time::setTimeScale(2.0F);
        LoopUnderTest test;

        test.loop.run(3);

        for (const float deltaTime : test.phases.gameplayDeltaTimes)
            CHECK(deltaTime == 2.0F * frameSeconds);
        for (const float unscaled : test.phases.gameplayUnscaledDeltaTimes)
            CHECK(unscaled == frameSeconds);

        TimeTestAccess::reset();
    }

    TEST_CASE("GameLoop kapt een haperend frame af op 0,25 s, vóór de tijdschaal", "[unit][core]")
    {
        TimeTestAccess::reset();
        Time::setTimeScale(2.0F);
        LoopUnderTest test;
        test.clock.setStep(std::chrono::seconds{2});

        test.loop.run(1);

        REQUIRE(test.phases.gameplayDeltaTimes.size() == 1);
        CHECK(test.phases.gameplayUnscaledDeltaTimes[0] == FrameTimer::maxDeltaTime);
        CHECK(test.phases.gameplayDeltaTimes[0] == 2.0F * FrameTimer::maxDeltaTime);

        TimeTestAccess::reset();
    }

    // ── Framerate ───────────────────────────────────────────────────────────

    TEST_CASE("GameLoop::setTargetFrameRate past de limiet aan, ook tijdens het spel", "[unit][core]")
    {
        LoopUnderTest test;

        test.loop.setTargetFrameRate(30);
        CHECK(test.loop.getTargetFrameRate() == 30);

        test.loop.setTargetFrameRate(-5);
        CHECK(test.loop.getTargetFrameRate() == 0);
    }
} // namespace engine
