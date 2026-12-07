#include "runtime/Animator.h"

#include <cmath>
#include <stdexcept>

namespace engine
{
    void Animator::update(float dt)
    {
        if (dt < 0.0f)
            return;

        if (playbackState == PlaybackState::Playing)
        {
            elapsedTime += dt * playbackSpeed;
        }
    }

    void Animator::play(AnimationClipHandle clip)
    {
        if (clip != currentClip || playbackState == PlaybackState::Stopped || playbackState == PlaybackState::Finished)
        {
            currentClip = clip;
            elapsedTime = 0.0F;
        }
        playbackState = PlaybackState::Playing;
    }

    void Animator::pause()
    {
        playbackState = PlaybackState::Paused;
    }
    void Animator::resume()
    {
        if (playbackState == PlaybackState::Paused)
        {
            playbackState = PlaybackState::Playing;
        }
    }
    void Animator::finish()
    {
        playbackState = PlaybackState::Finished;
    }

    void Animator::stop()
    {
        playbackState = PlaybackState::Stopped;
        elapsedTime = 0.0f;
    }

    void Animator::setPlaybackSpeed(float speed)
    {
        if (!std::isfinite(speed) || speed <= 0.0F)
        {
            throw std::invalid_argument("Playback speed must be finite and non-negative");
        }
        playbackSpeed = speed;
    }

    PlaybackState Animator::getPlaybackState() const
    {
        return playbackState;
    }
    AnimationClipHandle Animator::getCurrentClip() const
    {
        return currentClip;
    }
    float Animator::getElapsedTime() const
    {
        return elapsedTime;
    }
} // namespace engine
