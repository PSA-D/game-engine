#include "GameLoop.h"

#include "IClock.h"
#include "IGameLoopPhases.h"
#include "facades/Time.h"

namespace engine
{
    GameLoop::GameLoop(IGameLoopPhases& phases, IClock& clock, int targetFrameRate)
        : phases(phases)
        , frameTimer(clock)
        , frameLimiter(targetFrameRate)
    {
    }

    void GameLoop::run()
    {
        start();

        while (!quitRequested)
            tick();
    }

    void GameLoop::run(int maxFrames)
    {
        start();

        for (int frame = 0; frame < maxFrames && !quitRequested; ++frame)
            tick();
    }

    void GameLoop::requestQuit()
    {
        quitRequested = true;
    }

    bool GameLoop::isQuitRequested() const noexcept
    {
        return quitRequested;
    }

    void GameLoop::toggleEditing() const
    {
        phases.toggleEditing();
    }

    void GameLoop::setTargetFrameRate(int framesPerSecond)
    {
        frameLimiter.setTargetFrameRate(framesPerSecond);
    }

    int GameLoop::getTargetFrameRate() const noexcept
    {
        return frameLimiter.getTargetFrameRate();
    }

    std::uint64_t GameLoop::getFrameCount() const noexcept
    {
        return frameCount;
    }

    void GameLoop::start()
    {
        // Pas hier beginnen met meten, zodat de opstarttijd niet in de eerste deltaTime zit.
        frameTimer.reset();
        frameLimiter.reset();
    }

    bool GameLoop::tick()
    {
        Time::advance(frameTimer.tick());

        phases.input();
        if (phases.isQuitRequested())
        {
            requestQuit();
            return false;
        }

        phases.gameplay();
        phases.render();
        phases.present();

        ++frameCount;
        frameLimiter.wait();
        return true;
    }
} // namespace engine
