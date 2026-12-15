// Laag: UNIT. FrameLimiter. De deadlines worden getest zonder te slapen (nextDeadline);
// alleen de laatste test wacht echt, en controleert dan alleen een ondergrens (niet flaky).

#include "core/FrameLimiter.h"

#include <catch2/catch_test_macros.hpp>
#include <chrono>

namespace engine
{
    using namespace std::chrono_literals;
    using Clock = FrameLimiter::Clock;

    TEST_CASE("FrameLimiter bij 60 fps heeft een frameduur van 1/60 s", "[unit][core]")
    {
        const FrameLimiter limiter{60};

        const auto expected = std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>{1.0 / 60.0});

        CHECK(limiter.getTargetFrameRate() == 60);
        CHECK(limiter.getFrameDuration() == expected);
    }

    TEST_CASE("FrameLimiter met 0 is onbeperkt", "[unit][core]")
    {
        FrameLimiter limiter{0};

        CHECK(limiter.getFrameDuration() == Clock::duration::zero());

        const auto start = Clock::now();
        limiter.reset(start);
        limiter.wait(); // mag niet wachten

        CHECK(Clock::now() - start < 50ms);
    }

    TEST_CASE("FrameLimiter maakt van een negatieve framerate 0", "[unit][core]")
    {
        FrameLimiter limiter{-30};
        CHECK(limiter.getTargetFrameRate() == 0);

        limiter.setTargetFrameRate(-1);
        CHECK(limiter.getTargetFrameRate() == 0);
    }

    TEST_CASE("FrameLimiter::setTargetFrameRate past de limiet aan", "[unit][core]")
    {
        FrameLimiter limiter{60};

        limiter.setTargetFrameRate(30);

        CHECK(limiter.getTargetFrameRate() == 30);
        CHECK(limiter.getFrameDuration() ==
              std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>{1.0 / 30.0}));
    }

    TEST_CASE("FrameLimiter::nextDeadline ligt één frame na de vorige deadline als het frame op tijd was",
              "[unit][core]")
    {
        const FrameLimiter limiter{100}; // 10 ms per frame
        const Clock::time_point deadline{1s};

        const Clock::time_point next = limiter.nextDeadline(deadline, deadline + 1ms);

        CHECK(next == deadline + 10ms);
    }

    TEST_CASE("FrameLimiter::nextDeadline schuift op na een traag frame, zonder inhaalreeks", "[unit][core]")
    {
        const FrameLimiter limiter{100}; // 10 ms per frame
        const Clock::time_point deadline{1s};
        const Clock::time_point now = deadline + 35ms; // ruim drie frames te laat

        const Clock::time_point next = limiter.nextDeadline(deadline, now);

        CHECK(next == now + 10ms);
    }

    TEST_CASE("FrameLimiter::wait wacht minstens tot de deadline", "[unit][core]")
    {
        FrameLimiter limiter{100}; // 10 ms per frame

        const auto start = Clock::now();
        limiter.reset(start);
        limiter.wait();

        CHECK(Clock::now() - start >= 10ms);
    }
} // namespace engine
