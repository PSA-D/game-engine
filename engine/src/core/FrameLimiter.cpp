#include "FrameLimiter.h"

#include <algorithm>
#include <thread>

namespace engine
{
    FrameLimiter::FrameLimiter(int targetFrameRate)
        : targetFrameRate(std::max(0, targetFrameRate))
    {
    }

    void FrameLimiter::setTargetFrameRate(int framesPerSecond)
    {
        targetFrameRate = std::max(0, framesPerSecond);
    }

    int FrameLimiter::getTargetFrameRate() const noexcept
    {
        return targetFrameRate;
    }

    FrameLimiter::Clock::duration FrameLimiter::getFrameDuration() const noexcept
    {
        if (targetFrameRate == 0)
            return Clock::duration::zero();

        const std::chrono::duration<double> seconds{1.0 / targetFrameRate};
        return std::chrono::duration_cast<Clock::duration>(seconds);
    }

    void FrameLimiter::reset(Clock::time_point now)
    {
        deadline = now + getFrameDuration();
    }

    void FrameLimiter::wait()
    {
        if (targetFrameRate == 0)
            return;

        if (Clock::now() < deadline)
            waitUntil(deadline);

        deadline = nextDeadline(deadline, Clock::now());
    }

    FrameLimiter::Clock::time_point FrameLimiter::nextDeadline(Clock::time_point currentDeadline,
                                                               Clock::time_point now) const
    {
        const Clock::duration frameDuration = getFrameDuration();
        const Clock::time_point next = currentDeadline + frameDuration;

        return next > now ? next : now + frameDuration;
    }

    void FrameLimiter::waitUntil(Clock::time_point deadline)
    {
        if (deadline - Clock::now() > spinMargin)
            std::this_thread::sleep_until(deadline - spinMargin);

        while (Clock::now() < deadline)
            std::this_thread::yield();
    }
} // namespace engine
