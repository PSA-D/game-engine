#include "runtime/AudioSource.h"

#include <algorithm>

namespace engine
{
    AudioSource::AudioSource(GameObject& owner)
        : Component{owner}
    {
    }

    const AudioClipHandle& AudioSource::getAudioClip() const
    {
        return audioClip;
    }

    void AudioSource::setAudioClip(const AudioClipHandle& clip)
    {
        audioClip = clip;
    }

    float AudioSource::getVolume() const
    {
        return volume;
    }

    void AudioSource::setVolume(float newVolume)
    {
        volume = std::clamp(newVolume, 0.0F, 1.0F);
    }

    bool AudioSource::isLooping() const
    {
        return loop;
    }

    void AudioSource::setLooping(bool shouldLoop)
    {
        loop = shouldLoop;
    }

    bool AudioSource::isSpatial() const
    {
        return spatial;
    }

    void AudioSource::setSpatial(bool isSpatialSource)
    {
        spatial = isSpatialSource;
    }

    PlaybackState AudioSource::getPlaybackState() const
    {
        return playbackState;
    }

    void AudioSource::setPlaybackState(PlaybackState newState)
    {
        playbackState = newState;
    }

    bool AudioSource::isPlayOnAwake() const
    {
        return playOnAwake;
    }

    void AudioSource::setPlayOnAwake(bool PlayOnAwake)
    {
        playOnAwake = PlayOnAwake;
    }

    AudioCategory AudioSource::getCategory() const
    {
        return category;
    }

    void AudioSource::setCategory(AudioCategory newCategory)
    {
        category = newCategory;
    }

    bool AudioSource::isPlaying() const
    {
        return playbackState == PlaybackState::Playing;
    }

    bool AudioSource::isPaused() const
    {
        return playbackState == PlaybackState::Paused;
    }

    bool AudioSource::isStopped() const
    {
        return playbackState == PlaybackState::Stopped;
    }

    void AudioSource::play(bool shouldLoop)
    {
        loop = shouldLoop;
        ++playVersion;
        playbackState = PlaybackState::Playing;
    }

    void AudioSource::pause()
    {
        if (playbackState == PlaybackState::Playing)
        {
            playbackState = PlaybackState::Paused;
        }
    }

    void AudioSource::stop()
    {
        playbackState = PlaybackState::Stopped;
    }
} // namespace engine
