#pragma once

namespace engine::subsystems
{
    // Spaart frametijd op en geeft aan hoeveel vaste stappen de physics moet doen.
    // maxAccumulated begrenst de opgespaarde tijd, zodat een haperend frame geen lange inhaalreeks geeft.
    class FixedTimestep
    {
    public:
        FixedTimestep(float step, float maxAccumulated);
        void accumulate(float frameTime);
        [[nodiscard]] bool shouldStep() const;
        void consumeStep();
        [[nodiscard]] float getStep() const;

    private:
        float step;
        float accumulator{0.0F};
        float maxAccumulated;
    };
} // namespace engine::subsystems
