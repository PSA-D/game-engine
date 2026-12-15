#include "FixedTimestep.h"

#include <algorithm>
#include <stdexcept>

namespace engine::subsystems
{
    FixedTimestep::FixedTimestep(float step, float maxAccumulated)
        : step(step)
        , maxAccumulated(maxAccumulated)
    {
        if (step <= 0.0F)
            throw std::invalid_argument("FixedTimestep: step moet groter dan 0 zijn");
        if (maxAccumulated < step)
            throw std::invalid_argument("FixedTimestep: maxAccumulated moet minstens zo groot zijn als step");
    }

    void FixedTimestep::accumulate(float frameTime)
    {
        accumulator = std::min(accumulator + std::max(frameTime, 0.0F), maxAccumulated);
    }

    bool FixedTimestep::shouldStep() const
    {
        return accumulator >= step;
    }

    void FixedTimestep::consumeStep()
    {
        accumulator -= step;
    }

    float FixedTimestep::getStep() const
    {
        return step;
    }
} // namespace engine::subsystems

