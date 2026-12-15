#pragma once

#include "IClock.h"

namespace engine
{
    // De echte klok van de engine: std::chrono::steady_clock (loopt nooit terug, ook niet bij een
    // aanpassing van de systeemtijd).
    class SteadyClock final : public IClock
    {
    public:
        [[nodiscard]] TimePoint now() override
        {
            return Clock::now();
        }
    };
} // namespace engine
