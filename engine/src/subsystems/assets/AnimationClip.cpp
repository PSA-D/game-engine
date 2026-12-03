#include "subsystems/assets/AnimationClip.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace engine::subsystems::assets
{
    AnimationClip::AnimationClip(std::string clipName,
                                 SpriteSheet clipSpriteSheet,
                                 std::size_t firstFrame,
                                 std::size_t numberOfFrames,
                                 float secondsPerFrame,
                                 bool shouldLoop)
        : name(std::move(clipName))
        , spriteSheet(std::move(clipSpriteSheet))
        , startFrame(firstFrame)
        , frameCount(numberOfFrames)
        , frameDuration(secondsPerFrame)
        , loop(shouldLoop)
    {
        if (name.empty() || frameCount == 0 || startFrame > std::numeric_limits<std::size_t>::max() - frameCount)
        {
            throw std::invalid_argument("AnimationClip requires a name and a valid non-empty frame range");
        }
        if (!std::isfinite(frameDuration) || frameDuration <= 0.0F)
        {
            throw std::invalid_argument("AnimationClip frame duration must be finite and positive");
        }
    }

    const std::string& AnimationClip::getName() const noexcept
    {
        return name;
    }

    std::size_t AnimationClip::getFrame(float elapsedSeconds) const
    {
        if (!std::isfinite(elapsedSeconds))
        {
            throw std::invalid_argument("AnimationClip elapsed time must be finite");
        }
        const double elapsedFrames = std::floor(std::max(0.0, static_cast<double>(elapsedSeconds)) /
                                                static_cast<double>(frameDuration));
        std::size_t frameOffset = 0;
        if (loop)
        {
            frameOffset = static_cast<std::size_t>(
                std::fmod(elapsedFrames, static_cast<double>(frameCount)));
        }
        else
        {
            frameOffset = elapsedFrames >= static_cast<double>(frameCount)
                              ? frameCount - 1
                              : static_cast<std::size_t>(elapsedFrames);
        }
        return startFrame + frameOffset;
    }

    Rect AnimationClip::getFrameRect(std::size_t frameIndex) const
    {
        if (frameIndex < startFrame || frameIndex >= startFrame + frameCount)
        {
            throw std::out_of_range("AnimationClip frame index is outside the clip");
        }
        return spriteSheet.getFrameRect(frameIndex);
    }

    std::size_t AnimationClip::getFrameCount() const noexcept
    {
        return frameCount;
    }

    float AnimationClip::getFrameDuration() const noexcept
    {
        return frameDuration;
    }

    bool AnimationClip::isLooping() const noexcept
    {
        return loop;
    }

    TextureHandle AnimationClip::getTexture() const noexcept
    {
        return spriteSheet.getTexture();
    }
} // namespace engine::subsystems::assets
