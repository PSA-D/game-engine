#pragma once

#include "IClock.h"

namespace engine
{
    // Meet hoeveel tijd er tussen twee frames zit.
    // De gemeten tijd wordt afgekapt op maxDeltaTime, zodat één haperend frame (breakpoint, venster slepen)
    // geen enorme sprong in de simulatie geeft.
    class FrameTimer
    {
    public:
        static constexpr float maxDeltaTime{0.25F};

        explicit FrameTimer(IClock& clock);

        // Begint opnieuw met meten vanaf nu. Roep dit aan vlak voor het eerste frame,
        // anders telt de opstarttijd mee in de eerste deltaTime.
        void reset();

        // Seconden sinds de vorige tick() of reset(), tussen 0 en maxDeltaTime.
        [[nodiscard]] float tick();

    private:
        IClock& clock;
        IClock::TimePoint last;
    };
} // namespace engine
