#pragma once

#include "core/IClock.h"

#include <chrono>

namespace engine::test
{
    // Testdubbel voor IClock: elke now() geeft een vaste stap later dan de vorige.
    // Zo is de frametijd in een test precies bekend, zonder echt te wachten.
    class FakeClock final : public IClock
    {
    public:
        explicit FakeClock(Clock::duration step)
            : step(step)
        {
        }

        [[nodiscard]] TimePoint now() override
        {
            const TimePoint result = current;
            current += step;
            return result;
        }

        // Een eenmalige sprong vooruit, bijvoorbeeld om een haperend frame na te bootsen.
        void jump(Clock::duration duration)
        {
            current += duration;
        }

        void setStep(Clock::duration newStep)
        {
            step = newStep;
        }

    private:
        Clock::duration step;
        TimePoint current;
    };
} // namespace engine::test
