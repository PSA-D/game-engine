#include "subsystems/audio/SfxPlayer.h"

#include <algorithm>

namespace engine::subsystems
{
    SfxPlayer::SfxPlayer(platform::IAudioBackend& backend,
                         std::size_t maxVoices)
        : backend(backend)
        , maxVoices(maxVoices)
    {
    }

    platform::VoiceHandle SfxPlayer::play(
        const platform::IAudioClip& clip,
        float volume,
        float pitch)
    {
        if (activeSfx.size() >= maxVoices)
        {
            return {};
        }

        const auto voice =
            backend.play(
                clip,
                volume * categoryVolume,
                pitch,
                false);

        if (!voice.isValid())
        {
            return {};
        }

        ActiveSfx sfx;
        sfx.voice = voice;
        sfx.volume = volume;
        sfx.remaining = clip.getDuration();

        activeSfx.push_back(sfx);

        return voice;
    }

    void SfxPlayer::stop(platform::VoiceHandle voice)
    {
        backend.stop(voice);

        activeSfx.erase(
            std::remove_if(
                activeSfx.begin(),
                activeSfx.end(),
                [&](const ActiveSfx& sfx)
                {
                    return sfx.voice == voice;
                }),
            activeSfx.end());
    }

    void SfxPlayer::stopAll()
    {
        for (const auto& sfx : activeSfx)
        {
            backend.stop(sfx.voice);
        }

        activeSfx.clear();
    }

    void SfxPlayer::setCategoryVolume(float volume)
    {
        categoryVolume = volume;

        for (const auto& sfx : activeSfx)
        {
            backend.setVoiceVolume(
                sfx.voice,
                sfx.volume * categoryVolume);
        }
    }

    void SfxPlayer::update(float deltaTime)
    {
        for (auto& sfx : activeSfx)
        {
            sfx.remaining -= deltaTime;
        }

        activeSfx.erase(
            std::remove_if(
                activeSfx.begin(),
                activeSfx.end(),
                [](const ActiveSfx& sfx)
                {
                    return sfx.remaining <= 0.0F;
                }),
            activeSfx.end());
    }
}