#include "subsystems/debug/FpsCounter.h"

#include "subsystems/debug/IDebugUi.h"
#include "subsystems/debug/OverlayCorner.h"

#include <format>

namespace engine::subsystems
{
    namespace
    {
        constexpr float millisecondsPerSecond{1000.0F};
    } // namespace

    FpsCounter::FpsCounter(float refreshInterval)
        : refreshInterval(refreshInterval > 0.0F ? refreshInterval : defaultRefreshInterval)
    {
    }

    std::string FpsCounter::getName() const
    {
        return panelName;
    }

    void FpsCounter::update(float deltaTime)
    {
        if (deltaTime < 0.0F)
            return;

        accumulated += deltaTime;
        ++frameCount;

        // accumulated >= refreshInterval > 0, dus hier wordt nooit door 0 gedeeld.
        if (accumulated >= refreshInterval)
        {
            fps = static_cast<float>(frameCount) / accumulated;
            accumulated = 0.0F;
            frameCount = 0;
        }
    }

    void FpsCounter::draw(IDebugUi& ui)
    {
        ui.beginOverlay(panelName, OverlayCorner::TopRight);
        ui.text(getText());
        ui.endWindow();
    }

    float FpsCounter::getFps() const noexcept
    {
        return fps;
    }

    std::string FpsCounter::getText() const
    {
        const float frameTimeMs = fps > 0.0F ? millisecondsPerSecond / fps : 0.0F;
        return std::format("FPS: {:.0f} ({:.1f} ms)", fps, frameTimeMs);
    }
} // namespace engine::subsystems
