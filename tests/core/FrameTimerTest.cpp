// Laag: UNIT. FrameTimer met een FakeClock, zodat de gemeten tijd vastligt.

#include "core/FrameTimer.h"

#include "FakeClock.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <chrono>

namespace engine
{
    using namespace std::chrono_literals;

    TEST_CASE("FrameTimer meet de tijd sinds reset()", "[unit][core]")
    {
        test::FakeClock clock{16ms};
        FrameTimer timer{clock};

        timer.reset();

        CHECK(timer.tick() == Catch::Approx(0.016F));
    }

    TEST_CASE("FrameTimer meet elke tick de tijd sinds de vorige tick", "[unit][core]")
    {
        test::FakeClock clock{10ms};
        FrameTimer timer{clock};

        timer.reset();
        (void)timer.tick();

        CHECK(timer.tick() == Catch::Approx(0.010F));
        CHECK(timer.tick() == Catch::Approx(0.010F));
    }

    TEST_CASE("FrameTimer kapt een lange frametijd af op maxDeltaTime", "[unit][core]")
    {
        test::FakeClock clock{16ms};
        FrameTimer timer{clock};

        timer.reset();
        clock.jump(2s); // bijvoorbeeld een breakpoint of het venster slepen

        CHECK(timer.tick() == FrameTimer::maxDeltaTime);
    }

    TEST_CASE("FrameTimer geeft 0 als de klok niet verder is gegaan", "[unit][core]")
    {
        test::FakeClock clock{0ms};
        FrameTimer timer{clock};

        timer.reset();

        CHECK(timer.tick() == 0.0F);
    }
} // namespace engine
