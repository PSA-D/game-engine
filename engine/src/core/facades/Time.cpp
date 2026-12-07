#include "facades/Time.h"

#include <algorithm>

namespace engine
{
    namespace
    {
        constexpr std::array defaultChannelScales{1.0F, 1.0F, 1.0F, 1.0F, 1.0F};

        float clampScale(float scale) noexcept
        {
            return scale < 0.0F ? 0.0F : scale;
        }
    } // namespace

    float Time::unscaledDeltaTime{0.0F};
    float Time::timeScale{1.0F};
    std::array<float, Time::channelCount> Time::channelScales{defaultChannelScales};
    std::array<bool, Time::channelCount> Time::channelIgnoresTimeScale{};
    std::array<float, Time::channelCount> Time::channelDeltaTimes{};
    float Time::time{0.0F};
    float Time::unscaledTime{0.0F};
    std::uint64_t Time::frameCount{0};

    float Time::getDeltaTime() noexcept
    {
        return getDeltaTime(TimeChannel::Gameplay);
    }

    float Time::getUnscaledDeltaTime() noexcept
    {
        return unscaledDeltaTime;
    }

    float Time::getTimeScale() noexcept
    {
        return timeScale;
    }

    void Time::setTimeScale(float scale) noexcept
    {
        timeScale = clampScale(scale);
    }

    float Time::getDeltaTime(TimeChannel channel) noexcept
    {
        return channelDeltaTimes.at(indexOf(channel));
    }

    float Time::getTimeScale(TimeChannel channel) noexcept
    {
        return channelScales.at(indexOf(channel));
    }

    void Time::setTimeScale(TimeChannel channel, float scale) noexcept
    {
        channelScales.at(indexOf(channel)) = clampScale(scale);
    }

    bool Time::isIgnoringTimeScale(TimeChannel channel) noexcept
    {
        return channelIgnoresTimeScale.at(indexOf(channel));
    }

    void Time::setIgnoreTimeScale(TimeChannel channel, bool ignore) noexcept
    {
        channelIgnoresTimeScale.at(indexOf(channel)) = ignore;
    }

    float Time::getTime() noexcept
    {
        return time;
    }

    float Time::getUnscaledTime() noexcept
    {
        return unscaledTime;
    }

    std::uint64_t Time::getFrameCount() noexcept
    {
        return frameCount;
    }

    void Time::advance(float frameDeltaTime) noexcept
    {
        unscaledDeltaTime = std::max(frameDeltaTime, 0.0F);

        // Eén momentopname per frame: een schaal die tijdens het frame verandert, geldt pas vanaf het volgende.
        for (std::size_t i = 0; i < channelCount; ++i)
            channelDeltaTimes.at(i) = unscaledDeltaTime * effectiveScale(static_cast<TimeChannel>(i));

        time += getDeltaTime();
        unscaledTime += unscaledDeltaTime;
        ++frameCount;
    }

    void Time::reset() noexcept
    {
        unscaledDeltaTime = 0.0F;
        timeScale = 1.0F;
        channelScales = defaultChannelScales;
        channelIgnoresTimeScale.fill(false);
        channelDeltaTimes.fill(0.0F);
        time = 0.0F;
        unscaledTime = 0.0F;
        frameCount = 0;
    }

    std::size_t Time::indexOf(TimeChannel channel) noexcept
    {
        return static_cast<std::size_t>(channel);
    }

    float Time::effectiveScale(TimeChannel channel) noexcept
    {
        const std::size_t index = indexOf(channel);
        const float global = channelIgnoresTimeScale.at(index) ? 1.0F : timeScale;
        return global * channelScales.at(index);
    }
} // namespace engine
