#pragma once

#include <chrono>

namespace engine
{
    // Houdt de framerate op een maximum door aan het einde van elk frame te wachten.
    // Werkt met deadlines: elk frame heeft een vast eindmoment. Een te traag frame schuift de volgende deadline
    // op naar "nu + één frame", zodat er daarna geen inhaalreeks van snelle frames komt.
    class FrameLimiter
    {
    public:
        using Clock = std::chrono::steady_clock;

        // 0 = onbeperkt
        explicit FrameLimiter(int targetFrameRate);

        void setTargetFrameRate(int framesPerSecond);
        [[nodiscard]] int getTargetFrameRate() const noexcept;

        [[nodiscard]] Clock::duration getFrameDuration() const noexcept;

        // Legt de eerste deadline vast op "now + één frame". Roep dit aan vlak voor het eerste frame.
        void reset(Clock::time_point now = Clock::now());

        // Doet niets bij onbeperkte framerate
        void wait();

        // De deadline na currentDeadline
        [[nodiscard]] Clock::time_point nextDeadline(Clock::time_point currentDeadline, Clock::time_point now) const;

    private:
        // sleep_until is op Windows maar op ~15 ms nauwkeurig. Daarom slapen we tot spinMargin vóór de deadline
        // en wachten we de rest met yield().
        static constexpr std::chrono::milliseconds spinMargin{2};

        static void waitUntil(Clock::time_point deadline);

        int targetFrameRate;
        Clock::time_point deadline;
    };
} // namespace engine
