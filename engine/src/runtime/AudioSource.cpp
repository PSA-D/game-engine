#include "runtime/AudioSource.h"

namespace engine
{
    using engine::PlaybackState;

    const engine::assets::AudioClipHandle&
    AudioSource::getAudioClip() const
    {
        return audioClip;
    }

    void AudioSource::setAudioClip(
        const engine::assets::AudioClipHandle& clip)
    {
        audioClip = clip;
    }

    float AudioSource::getVolume() const
    {
        return volume;
    }

    void AudioSource::setVolume(float newVolume)
    {
        volume = newVolume;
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

    void AudioSource::setPlayOnAwake(bool enabled)
    {
        playOnAwake = enabled;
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
}