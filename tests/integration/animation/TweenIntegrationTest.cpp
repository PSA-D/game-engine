#include "core/EngineImpl.h"
#include "facades/Time.h"
#include "facades/TweenFacade.h"
#include "runtime/BehaviourScript.h"
#include "runtime/GameObject.h"
#include "runtime/Level.h"
#include "runtime/Scene.h"
#include "runtime/SceneManager.h"
#include "runtime/Transform.h"

#include <SDL3/SDL.h>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <stdexcept>

using Catch::Approx;

namespace
{
    struct SdlGuard
    {
        SdlGuard()
        {
            SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
            if (!SDL_Init(SDL_INIT_VIDEO))
                FAIL("SDL_Init failed: " << SDL_GetError());
        }

        ~SdlGuard()
        {
            SDL_SetEventEnabled(SDL_EVENT_WINDOW_FOCUS_LOST, true);
            SDL_SetEventEnabled(SDL_EVENT_WINDOW_FOCUS_GAINED, true);
            SDL_QuitSubSystem(SDL_INIT_VIDEO);
        }

        SdlGuard(const SdlGuard&) = delete;
        SdlGuard& operator=(const SdlGuard&) = delete;
    };

    // Removes the OS noise that a freshly created window produces, so that only the
    // events pushed by the test reach the InputSubsystem. Call right after creating the engine.
    void silenceWindowNoise()
    {
        // The test never pushes focus events, so the OS can't produce them either.
        SDL_SetEventEnabled(SDL_EVENT_WINDOW_FOCUS_LOST, false);
        SDL_SetEventEnabled(SDL_EVENT_WINDOW_FOCUS_GAINED, false);

        // Drop whatever the window creation already queued.
        SDL_PumpEvents();
        SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
    }

    void pushQuitEvent()
    {
        SDL_Event event{};
        event.type = SDL_EVENT_QUIT;
        REQUIRE(SDL_PushEvent(&event));
    }

    struct TweenRunReport
    {
        engine::TweenId id{0};
        bool wasAliveDuringRun{false};
        bool onCompleteCalled{false};
        bool deadAfterComplete{false};
        engine::Vector2 finalPosition{0.0F, 0.0F};
        bool timedOut{false};
    };

    class TweenIntegrationProbe final : public engine::BehaviourScript
    {
    public:
        explicit TweenIntegrationProbe(engine::GameObject& owner, TweenRunReport& report)
            : BehaviourScript(owner)
            , report_(report)
        {
        }

        void onStart() override
        {
            report_.id = engine::TweenFacade::moveTo(getOwner(),
                                                     {10.0F, 20.0F},
                                                     0.05F,
                                                     engine::Easing::Linear,
                                                     [this]() { report_.onCompleteCalled = true; });

            report_.wasAliveDuringRun = engine::TweenFacade::isAlive(report_.id);
        }

        void onUpdate() override
        {
            elapsed_ += engine::Time::getDeltaTime();

            if (report_.onCompleteCalled)
            {
                report_.deadAfterComplete = !engine::TweenFacade::isAlive(report_.id);
                report_.finalPosition = getOwner().getTransform().getLocalPosition();
                pushQuitEvent(); // <-- Stop the loop ONLY after the tween completes!
                return;
            }

            // Safety guard so a broken tween never hangs the test runner
            if (elapsed_ > 1.0F)
            {
                report_.timedOut = true;
                pushQuitEvent();
            }
        }

    private:
        TweenRunReport& report_;
        float elapsed_{0.0F};
    };
} // namespace

TEST_CASE("TweenFacade works end-to-end inside Engine::run()", "[Integration][Tween]")
{
    TweenRunReport report;

    {
        SdlGuard sdl;

        engine::EngineConfig config;
        config.appName = "TweenIntegrationTest";
        config.platformBackend = engine::PlatformBackend::SDL3;

        engine::EngineImpl engine{config};
        silenceWindowNoise();

        engine::Scene& scene = engine.getSceneManager().createScene("TweenFacade");
        engine.getSceneManager().activateScene(scene);

        engine::Level& level = scene.createLevel("TestLevel");
        scene.activateLevel(level);
        engine::Region& region = level.createRegion("TestRegion");
        level.activateRegion(region);

        auto& player = scene.createGameObject("Player");
        player.getTransform().setLocalPosition({0.0F, 0.0F});
        player.addComponent<TweenIntegrationProbe>(report);

        engine.run();
    }

    REQUIRE_FALSE(report.timedOut);
    REQUIRE(report.id != 0U);
    REQUIRE(report.wasAliveDuringRun);
    REQUIRE(report.onCompleteCalled);
    REQUIRE(report.deadAfterComplete);
    REQUIRE(report.finalPosition.x == Approx(10.0F));
    REQUIRE(report.finalPosition.y == Approx(20.0F));

    REQUIRE_THROWS_AS((void)engine::TweenFacade::isAlive(report.id), std::logic_error);
}
