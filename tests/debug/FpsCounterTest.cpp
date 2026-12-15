#include "subsystems/debug/FpsCounter.h"

#include "SpyDebugUi.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <vector>

namespace engine::subsystems
{
    using Catch::Matchers::WithinAbs;

    namespace
    {
        constexpr float frame60{1.0F / 60.0F};
        constexpr float frame40{0.025F};

        // Machten van 2 zijn exact als float: 16 × 1/64 en 8 × 1/32 zijn precies 0,25 s,
        // zodat een test exact op een verversing uitkomt zonder overgebleven tijd.
        constexpr float frame64{1.0F / 64.0F};
        constexpr float frame32{1.0F / 32.0F};

        void runFrames(FpsCounter& counter, int frames, float deltaTime)
        {
            for (int i = 0; i < frames; ++i)
                counter.update(deltaTime);
        }
    } // namespace

    TEST_CASE("FpsCounter heeft de naam FPS", "[unit][debug]")
    {
        const FpsCounter counter;

        CHECK(counter.getName() == "FPS");
    }

    TEST_CASE("FpsCounter begint op 0 en is onzichtbaar", "[unit][debug]")
    {
        const FpsCounter counter;

        CHECK(counter.getFps() == 0.0F);
        CHECK_FALSE(counter.isVisible());
    }

    TEST_CASE("FpsCounter ververst pas na het interval van 0,25 s", "[unit][debug]")
    {
        FpsCounter counter;

        runFrames(counter, 10, frame60); // ~0,167 s

        CHECK(counter.getFps() == 0.0F);
    }

    TEST_CASE("FpsCounter berekent de framerate uit frames en verstreken tijd", "[unit][debug]")
    {
        FpsCounter counter;

        SECTION("60 fps")
        {
            runFrames(counter, 20, frame60);
            CHECK_THAT(counter.getFps(), WithinAbs(60.0, 0.01));
        }

        SECTION("40 fps")
        {
            runFrames(counter, 12, frame40);
            CHECK_THAT(counter.getFps(), WithinAbs(40.0, 0.01));
        }

        SECTION("ongelijke frametijden: 3 frames in 0,3 s geeft 10 fps")
        {
            counter.update(0.05F);
            counter.update(0.05F);
            counter.update(0.2F);
            CHECK_THAT(counter.getFps(), WithinAbs(10.0, 0.01));
        }
    }

    TEST_CASE("FpsCounter wordt periodiek bijgewerkt", "[unit][debug]")
    {
        FpsCounter counter;

        runFrames(counter, 16, frame64); // precies 0,25 s
        REQUIRE_THAT(counter.getFps(), WithinAbs(64.0, 0.01));

        runFrames(counter, 8, frame32); // weer precies 0,25 s
        CHECK_THAT(counter.getFps(), WithinAbs(32.0, 0.01));
    }

    TEST_CASE("FpsCounter houdt de waarde vast tussen twee verversingen", "[unit][debug]")
    {
        FpsCounter counter;

        runFrames(counter, 16, frame64);
        REQUIRE_THAT(counter.getFps(), WithinAbs(64.0, 0.01));

        runFrames(counter, 7, frame32); // 0,219 s: nog geen nieuwe meting

        CHECK_THAT(counter.getFps(), WithinAbs(64.0, 0.01));
    }

    TEST_CASE("FpsCounter met een eigen interval", "[unit][debug]")
    {
        FpsCounter counter{1.0F};

        runFrames(counter, 30, frame60); // 0,5 s
        CHECK(counter.getFps() == 0.0F);

        runFrames(counter, 31, frame60); // > 1 s
        CHECK_THAT(counter.getFps(), WithinAbs(60.0, 0.01));
    }

    TEST_CASE("FpsCounter met een ongeldig interval valt terug op 0,25 s", "[unit][debug]")
    {
        FpsCounter counter{0.0F};

        runFrames(counter, 20, frame60);

        CHECK_THAT(counter.getFps(), WithinAbs(60.0, 0.01));
    }

    TEST_CASE("FpsCounter crasht niet bij deltaTime 0 en negeert negatieve tijd", "[unit][debug]")
    {
        FpsCounter counter;

        runFrames(counter, 100, 0.0F);
        runFrames(counter, 10, -1.0F);

        CHECK(counter.getFps() == 0.0F);
        CHECK(counter.getText() == "FPS: 0 (0.0 ms)");
    }

    TEST_CASE("FpsCounter tekent een overlay rechtsboven met FPS en frametijd", "[unit][debug]")
    {
        FpsCounter counter;
        testing::SpyDebugUi ui;
        runFrames(counter, 20, frame60);

        counter.draw(ui);

        const std::vector<std::string> expected{
            "beginOverlay:FPS:TopRight",
            "text:FPS: 60 (16.7 ms)",
            "endWindow",
        };
        CHECK(ui.calls == expected);
    }
} // namespace engine::subsystems
