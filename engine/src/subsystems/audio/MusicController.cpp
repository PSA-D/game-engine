#include "subsystems/audio/MusicController.h"

#include <algorithm>
#include <cmath>

namespace engine::subsystems
{
    MusicController::MusicController(platform::IAudioBackend& backend)
        : backend(backend)
    {
    }

    MusicInstance* MusicController::findInstance(platform::VoiceHandle voice)
    {
        for (auto& instance : activeMusic)
        {
            if (instance.voice == voice)
            {
                return &instance;
            }
        }

        return nullptr;
    }

    platform::VoiceHandle MusicController::play(
        const platform::IAudioClip& clip,
        bool loop,
        float fadeIn)
    {
        constexpr float INITIAL_VOLUME = 1.0F;

        const bool hasFadeIn = fadeIn > 0.0F;
        const float startVolume = hasFadeIn ? 0.0F : INITIAL_VOLUME;

        const auto voice = backend.play(
            clip,
            startVolume * categoryVolume,
            1.0F,
            loop);

        if (!voice.isValid())
        {
            return {};
        }

        MusicInstance instance;
        instance.voice = voice;
        instance.volume = startVolume;
        instance.fadeElapsed = 0.0F;
        instance.stopWhenFaded = false;

        if (hasFadeIn)
        {
            instance.fadeFrom = 0.0F;
            instance.fadeTo = INITIAL_VOLUME;
            instance.fadeDuration = fadeIn;
        }
        else
        {
            instance.fadeFrom = INITIAL_VOLUME;
            instance.fadeTo = INITIAL_VOLUME;
            instance.fadeDuration = 0.0F;
        }

        activeMusic.push_back(instance);
        return voice;
    }

    void MusicController::stop(platform::VoiceHandle voice, float fadeOut)
    {
        MusicInstance* instance = findInstance(voice);
        if (instance == nullptr)
        {
            return;
        }

        if (fadeOut <= 0.0F)
        {
            backend.stop(voice);
            std::erase_if(
                activeMusic,
                [voice](const MusicInstance& item)
                {
                    return item.voice == voice;
                });
            return;
        }

        instance->fadeFrom = instance->volume;
        instance->fadeTo = 0.0F;
        instance->fadeDuration = fadeOut;
        instance->fadeElapsed = 0.0F;
        instance->stopWhenFaded = true;
    }

    void MusicController::pause(platform::VoiceHandle voice)
    {
        backend.pause(voice);
    }

    void MusicController::resume(platform::VoiceHandle voice)
    {
        backend.resume(voice);
    }

    void MusicController::setVolume(platform::VoiceHandle voice, float volume)
    {
        MusicInstance* instance = findInstance(voice);
        if (instance == nullptr)
        {
            return;
        }

        const float clampedVolume = std::max(0.0F, volume);
        instance->volume = clampedVolume;
        instance->fadeFrom = clampedVolume;
        instance->fadeTo = clampedVolume;
        instance->fadeDuration = 0.0F;
        instance->fadeElapsed = 0.0F;

        backend.setVoiceVolume(voice, instance->volume * categoryVolume);
    }

    void MusicController::fadeTo(
        platform::VoiceHandle voice,
        float targetVolume,
        float duration)
    {
        MusicInstance* instance = findInstance(voice);
        if (instance == nullptr)
        {
            return;
        }

        const float clampedTarget = std::max(0.0F, targetVolume);

        if (duration <= 0.0F)
        {
            instance->volume = clampedTarget;
            instance->fadeFrom = clampedTarget;
            instance->fadeTo = clampedTarget;
            instance->fadeDuration = 0.0F;
            instance->fadeElapsed = 0.0F;
            backend.setVoiceVolume(voice, instance->volume * categoryVolume);
            return;
        }

        instance->fadeFrom = instance->volume;
        instance->fadeTo = clampedTarget;
        instance->fadeDuration = duration;
        instance->fadeElapsed = 0.0F;
    }

    void MusicController::setCategoryVolume(float volume)
    {
        categoryVolume = std::max(0.0F, volume);

        for (const auto& music : activeMusic)
        {
            backend.setVoiceVolume(music.voice, music.volume * categoryVolume);
        }
    }

    void MusicController::stopAll()
    {
        for (const auto& music : activeMusic)
        {
            backend.stop(music.voice);
        }

        activeMusic.clear();
    }

    void MusicController::update(float deltaTime)
    {
        if (deltaTime <= 0.0F || activeMusic.empty())
        {
            return;
        }

        for (auto it = activeMusic.begin(); it != activeMusic.end();)
        {
            MusicInstance& instance = *it;

            if (instance.fadeDuration > 0.0F && instance.fadeElapsed < instance.fadeDuration)
            {
                instance.fadeElapsed = std::min(
                    instance.fadeDuration,
                    instance.fadeElapsed + deltaTime);

                const float t = instance.fadeElapsed / instance.fadeDuration;
                instance.volume = std::lerp(instance.fadeFrom, instance.fadeTo, t);

                backend.setVoiceVolume(
                    instance.voice,
                    instance.volume * categoryVolume);

                if (instance.fadeElapsed >= instance.fadeDuration && instance.stopWhenFaded)
                {
                    backend.stop(instance.voice);
                    it = activeMusic.erase(it);
                    continue;
                }
            }

            ++it;
        }
    }
}