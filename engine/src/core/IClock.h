#pragma once

#include <chrono>

namespace engine
{
    // Bron van de huidige tijd voor de GameLoop.
    // De engine gebruikt SteadyClock; tests geven een FakeClock mee, zodat de frametijd vastligt.
    class IClock
    {
    public:
        using Clock = std::chrono::steady_clock;
        using TimePoint = Clock::time_point;

        IClock() = default;
        virtual ~IClock() = default;

        IClock(const IClock&) = delete;
        auto operator=(const IClock&) -> IClock& = delete;
        IClock(IClock&&) = delete;
        auto operator=(IClock&&) -> IClock& = delete;

        [[nodiscard]] virtual TimePoint now() = 0;
    };
} // namespace engine
