#include "runtime/AudioSource.h"

namespace engine
{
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

    bool AudioSource::isSpatial() const
    {
        return spatial;
    }

    bool AudioSource::isPlayRequested() const
    {
        return playRequested;
    }

    void AudioSource::play(bool shouldLoop)
    {
        loop = shouldLoop;
        playRequested = true;
    }

    void AudioSource::pause()
    {
        playRequested = false;
    }

    void AudioSource::stop()
    {
        playRequested = false;
    }
}