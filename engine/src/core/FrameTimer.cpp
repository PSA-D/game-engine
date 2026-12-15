#include "FrameTimer.h"

#include <algorithm>
#include <chrono>

namespace engine
{
    FrameTimer::FrameTimer(IClock& clock)
        : clock(clock)
    {
    }

    void FrameTimer::reset()
    {
        last = clock.now();
    }

    float FrameTimer::tick()
    {
        const IClock::TimePoint now = clock.now();
        const float elapsed = std::chrono::duration<float>(now - last).count();
        last = now;

        return std::clamp(elapsed, 0.0F, maxDeltaTime);
    }
} // namespace engine
