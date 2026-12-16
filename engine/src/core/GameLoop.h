#pragma once

#include "FrameLimiter.h"
#include "FrameTimer.h"

#include <cstdint>

namespace engine
{
    class IClock;
    class IGameLoopPhases;

    // De hoofdlus van de engine. Per frame:
    //   1. Time vooruitzetten (FrameTimer)
    //   2. input → stop bij quit → gameplay → render → present (IGameLoopPhases)
    //   3. wachten tot het volgende frame (FrameLimiter)
    // Welke subsystemen er in een fase zitten, weet de GameLoop niet; dat regelt EngineLoopPhases.
    class GameLoop
    {
    public:
        // targetFrameRate: maximaal aantal frames per seconde, 0 = onbeperkt.
        GameLoop(IGameLoopPhases& phases, IClock& clock, int targetFrameRate);

        GameLoop(const GameLoop&) = delete;
        auto operator=(const GameLoop&) -> GameLoop& = delete;
        GameLoop(GameLoop&&) = delete;
        auto operator=(GameLoop&&) -> GameLoop& = delete;
        ~GameLoop() = default;

        void run();
        void run(int maxFrames);
        void toggleEditing() const;

        void requestQuit();
        [[nodiscard]] bool isQuitRequested() const noexcept;

        void setTargetFrameRate(int framesPerSecond);
        [[nodiscard]] int getTargetFrameRate() const noexcept;
        [[nodiscard]] std::uint64_t getFrameCount() const noexcept;

    private:
        void start();

        // Eén frame
        bool tick();

        IGameLoopPhases& phases;
        FrameTimer frameTimer;
        FrameLimiter frameLimiter;

        bool quitRequested{false};
        std::uint64_t frameCount{0};
    };
} // namespace engine
