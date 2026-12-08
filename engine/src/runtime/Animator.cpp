#include "runtime/Animator.h"

#include <cmath>
#include <stdexcept>
#include <utility>

namespace engine
{
    Animator::Animator(GameObject& owner, float speed)
        : Component(owner)
    {
        if (!std::isfinite(speed) || speed <= 0.0f)
        {
            throw std::invalid_argument("Playback speed must be finite and positive");
        }
        playbackSpeed = speed;
    }

    void Animator::addClip(std::string name, AnimationClipHandle clip)
    {
        if (name.empty() || !clip.isValid())
            throw std::invalid_argument("Animation clip needs a name and a valid handle");

        clips[std::move(name)] = clip;
    }
    void Animator::removeClip(const std::string& name)
    {
        const auto found = clips.find(name);
        if (found == clips.end())
            return;

        // Als het de huidige is, reset alle waarden
        if (found->second == currentClip)
        {
            currentName.clear();
            currentClip = {};
            playbackState = PlaybackState::Stopped;
            elapsedTime = 0.0f;
        }
        clips.erase(found);
    }
    bool Animator::hasClip(const std::string& name) const
    {
        return clips.contains(name);
    }

    void Animator::update(float dt)
    {
        if (!std::isfinite(dt) || dt < 0.0f)
            return;

        if (playbackState == PlaybackState::Playing)
        {
            elapsedTime += dt * playbackSpeed;
        }
    }

    void Animator::play(const std::string& name)
    {
        const auto found = clips.find(name);
        if (found == clips.end())
            throw std::invalid_argument("Animation clip " + name + " not found");

        const AnimationClipHandle clip = found->second;
        // Als het niet de huidige clip is, reset de tijd
        if (clip != currentClip || playbackState == PlaybackState::Stopped || playbackState == PlaybackState::Finished)
        {
            currentClip = clip;
            elapsedTime = 0.0f;
        }

        currentName = name;
        playbackState = PlaybackState::Playing;
    }

    void Animator::pause()
    {
        if (playbackState == PlaybackState::Playing)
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
        if (playbackState == PlaybackState::Playing)
            playbackState = PlaybackState::Finished;
    }

    void Animator::stop()
    {
        playbackState = PlaybackState::Stopped;
        elapsedTime = 0.0f;
    }

    void Animator::setPlaybackSpeed(float speed)
    {
        if (!std::isfinite(speed) || speed <= 0.0f)
        {
            throw std::invalid_argument("Playback speed must be finite and positive");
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
    const std::string& Animator::getCurrentClipName() const
    {
        return currentName;
    }
    float Animator::getElapsedTime() const
    {
        return elapsedTime;
    }
} // namespace engine
