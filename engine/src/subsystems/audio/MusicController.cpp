#include "subsystems/audio/MusicController.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace engine::subsystems
{
    namespace
    {
        [[nodiscard]] float sanitizeVolume(float volume)
        {
            if (!(volume > 0.0F))
            {
                return 0.0F;
            }
            return std::min(volume, 1.0F);
        }

        [[nodiscard]] float sanitizeDuration(float duration)
        {
            if (!(duration > 0.0F))
            {
                return 0.0F;
            }
            return duration;
        }
    } // namespace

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

    const MusicInstance* MusicController::findInstance(platform::VoiceHandle voice) const
    {
        for (const auto& instance : activeMusic)
        {
            if (instance.voice == voice)
            {
                return &instance;
            }
        }

        return nullptr;
    }

    MusicController::LayerEntry* MusicController::findLayer(std::string_view layerName)
    {
        const auto it = layers.find(std::string(layerName));
        if (it == layers.end())
        {
            return nullptr;
        }
        return &it->second;
    }

    const MusicController::LayerEntry* MusicController::findLayer(std::string_view layerName) const
    {
        const auto it = layers.find(std::string(layerName));
        if (it == layers.end())
        {
            return nullptr;
        }
        return &it->second;
    }

    MusicController::LayerEntry* MusicController::findLayerByVoice(platform::VoiceHandle voice)
    {
        for (auto& [name, layer] : layers)
        {
            if (layer.voice == voice)
            {
                return &layer;
            }
        }
        return nullptr;
    }

    void MusicController::detachVoiceFromLayers(platform::VoiceHandle voice)
    {
        for (auto& [name, layer] : layers)
        {
            if (layer.voice == voice)
            {
                layer.voice = {};
                layer.active = false;
                layer.paused = false;
                layer.pauseWhenFaded = false;
            }
        }
    }

    platform::VoiceHandle MusicController::play(const platform::IAudioClip& clip, bool loop, float fadeIn)
    {
        constexpr float INITIAL_VOLUME = 1.0F;

        const float safeFadeIn = sanitizeDuration(fadeIn);
        const bool hasFadeIn = safeFadeIn > 0.0F;
        const float startVolume = hasFadeIn ? 0.0F : INITIAL_VOLUME;

        const auto voice = backend.play(clip, startVolume * categoryVolume, 1.0F, loop);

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
            instance.fadeDuration = safeFadeIn;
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
            detachVoiceFromLayers(voice);
            return;
        }

        const float safeFadeOut = sanitizeDuration(fadeOut);
        if (safeFadeOut <= 0.0F)
        {
            backend.stop(voice);
            detachVoiceFromLayers(voice);
            std::erase_if(activeMusic, [voice](const MusicInstance& item) { return item.voice == voice; });
            return;
        }

        instance->fadeFrom = instance->volume;
        instance->fadeTo = 0.0F;
        instance->fadeDuration = safeFadeOut;
        instance->fadeElapsed = 0.0F;
        instance->stopWhenFaded = true;
        if (LayerEntry* layer = findLayerByVoice(voice))
        {
            layer->pauseWhenFaded = false;
        }
    }

    void MusicController::pause(platform::VoiceHandle voice)
    {
        if (LayerEntry* layer = findLayerByVoice(voice))
        {
            layer->paused = true;
            layer->pauseWhenFaded = false;
        }
        backend.pause(voice);
    }

    void MusicController::resume(platform::VoiceHandle voice)
    {
        if (LayerEntry* layer = findLayerByVoice(voice))
        {
            layer->paused = false;
            layer->pauseWhenFaded = false;
        }
        backend.resume(voice);
    }

    void MusicController::setVolume(platform::VoiceHandle voice, float volume)
    {
        MusicInstance* instance = findInstance(voice);
        if (instance == nullptr)
        {
            return;
        }

        const float clampedVolume = sanitizeVolume(volume);
        instance->volume = clampedVolume;
        instance->fadeFrom = clampedVolume;
        instance->fadeTo = clampedVolume;
        instance->fadeDuration = 0.0F;
        instance->fadeElapsed = 0.0F;
        instance->stopWhenFaded = false;

        if (LayerEntry* layer = findLayerByVoice(voice))
        {
            layer->targetVolume = clampedVolume;
            layer->pauseWhenFaded = false;
        }

        backend.setVoiceVolume(voice, instance->volume * categoryVolume);
    }

    void MusicController::fadeTo(platform::VoiceHandle voice, float targetVolume, float duration)
    {
        MusicInstance* instance = findInstance(voice);
        if (instance == nullptr)
        {
            return;
        }

        const float clampedTarget = sanitizeVolume(targetVolume);
        const float safeDuration = sanitizeDuration(duration);

        if (LayerEntry* layer = findLayerByVoice(voice))
        {
            layer->targetVolume = clampedTarget;
            layer->pauseWhenFaded = false;
        }

        if (safeDuration <= 0.0F)
        {
            instance->volume = clampedTarget;
            instance->fadeFrom = clampedTarget;
            instance->fadeTo = clampedTarget;
            instance->fadeDuration = 0.0F;
            instance->fadeElapsed = 0.0F;
            instance->stopWhenFaded = false;
            backend.setVoiceVolume(voice, instance->volume * categoryVolume);
            return;
        }

        instance->fadeFrom = instance->volume;
        instance->fadeTo = clampedTarget;
        instance->fadeDuration = safeDuration;
        instance->fadeElapsed = 0.0F;
        instance->stopWhenFaded = false;
    }

    platform::VoiceHandle MusicController::playLayer(
        std::string_view layerName, const platform::IAudioClip& clip, float volume, bool loop, float fadeIn)
    {
        const std::string key(layerName);
        if (LayerEntry* existing = findLayer(key); existing != nullptr && existing->voice.isValid())
        {
            stop(existing->voice, 0.0F);
        }

        const float safeVolume = sanitizeVolume(volume);
        const float safeFadeIn = sanitizeDuration(fadeIn);
        const bool hasFadeIn = safeFadeIn > 0.0F;
        const float startVolume = hasFadeIn ? 0.0F : safeVolume;

        const platform::VoiceHandle voice = backend.play(clip, startVolume * categoryVolume, 1.0F, loop);
        if (!voice.isValid())
        {
            LayerEntry entry;
            entry.name = key;
            entry.targetVolume = safeVolume;
            entry.active = false;
            entry.paused = false;
            layers[key] = std::move(entry);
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
            instance.fadeTo = safeVolume;
            instance.fadeDuration = safeFadeIn;
        }
        else
        {
            instance.fadeFrom = safeVolume;
            instance.fadeTo = safeVolume;
            instance.fadeDuration = 0.0F;
        }

        activeMusic.push_back(instance);

        LayerEntry entry;
        entry.name = key;
        entry.voice = voice;
        entry.targetVolume = safeVolume;
        entry.paused = false;
        entry.active = true;
        entry.pauseWhenFaded = false;
        layers[key] = std::move(entry);

        return voice;
    }

    void MusicController::stopLayer(std::string_view layerName, float fadeOut)
    {
        LayerEntry* layer = findLayer(layerName);
        if (layer == nullptr)
        {
            return;
        }

        const platform::VoiceHandle voice = layer->voice;
        const float safeFadeOut = sanitizeDuration(fadeOut);

        if (!voice.isValid())
        {
            layer->active = false;
            layer->paused = false;
            layer->pauseWhenFaded = false;
            return;
        }

        if (safeFadeOut <= 0.0F)
        {
            stop(voice, 0.0F);
            return;
        }

        layer->pauseWhenFaded = false;
        stop(voice, safeFadeOut);
    }

    void MusicController::pauseLayer(std::string_view layerName, float fadeOut)
    {
        LayerEntry* layer = findLayer(layerName);
        if (layer == nullptr || !layer->voice.isValid() || !layer->active)
        {
            return;
        }

        const float safeFadeOut = sanitizeDuration(fadeOut);
        if (safeFadeOut <= 0.0F)
        {
            layer->paused = true;
            layer->pauseWhenFaded = false;
            backend.pause(layer->voice);
            return;
        }

        MusicInstance* instance = findInstance(layer->voice);
        if (instance == nullptr)
        {
            layer->paused = true;
            backend.pause(layer->voice);
            return;
        }

        layer->pauseWhenFaded = true;
        instance->fadeFrom = instance->volume;
        instance->fadeTo = 0.0F;
        instance->fadeDuration = safeFadeOut;
        instance->fadeElapsed = 0.0F;
        instance->stopWhenFaded = false;
    }

    void MusicController::resumeLayer(std::string_view layerName, float fadeIn)
    {
        LayerEntry* layer = findLayer(layerName);
        if (layer == nullptr || !layer->voice.isValid() || !layer->active)
        {
            return;
        }

        const float safeFadeIn = sanitizeDuration(fadeIn);
        layer->paused = false;
        layer->pauseWhenFaded = false;
        backend.resume(layer->voice);

        MusicInstance* instance = findInstance(layer->voice);
        if (instance == nullptr)
        {
            return;
        }

        const float desiredVolume = layer->targetVolume > 0.0F ? layer->targetVolume : 1.0F;
        layer->targetVolume = desiredVolume;

        if (safeFadeIn <= 0.0F)
        {
            instance->volume = desiredVolume;
            instance->fadeFrom = desiredVolume;
            instance->fadeTo = desiredVolume;
            instance->fadeDuration = 0.0F;
            instance->fadeElapsed = 0.0F;
            instance->stopWhenFaded = false;
            backend.setVoiceVolume(layer->voice, instance->volume * categoryVolume);
            return;
        }

        instance->volume = 0.0F;
        instance->fadeFrom = 0.0F;
        instance->fadeTo = desiredVolume;
        instance->fadeDuration = safeFadeIn;
        instance->fadeElapsed = 0.0F;
        instance->stopWhenFaded = false;
        backend.setVoiceVolume(layer->voice, 0.0F);
    }

    void MusicController::setLayerVolume(std::string_view layerName, float volume, float fadeDuration)
    {
        LayerEntry* layer = findLayer(layerName);
        if (layer == nullptr)
        {
            return;
        }

        const float clampedVolume = sanitizeVolume(volume);
        layer->targetVolume = clampedVolume;
        layer->pauseWhenFaded = false;

        if (!layer->voice.isValid())
        {
            return;
        }

        const float safeDuration = sanitizeDuration(fadeDuration);
        if (safeDuration <= 0.0F)
        {
            setVolume(layer->voice, clampedVolume);
        }
        else
        {
            fadeTo(layer->voice, clampedVolume, safeDuration);
        }
    }

    platform::VoiceHandle MusicController::crossfade(std::string_view fromLayer,
                                                     std::string_view toLayer,
                                                     const platform::IAudioClip& toClip,
                                                     float targetVolume,
                                                     float duration,
                                                     bool loop)
    {
        const float safeDuration = sanitizeDuration(duration);
        if (fromLayer != toLayer)
        {
            stopLayer(fromLayer, safeDuration);
        }
        return playLayer(toLayer, toClip, targetVolume, loop, safeDuration);
    }

    bool MusicController::hasLayer(std::string_view layerName) const
    {
        const LayerEntry* layer = findLayer(layerName);
        return layer != nullptr && layer->active && layer->voice.isValid();
    }

    bool MusicController::isLayerPaused(std::string_view layerName) const
    {
        const LayerEntry* layer = findLayer(layerName);
        return layer != nullptr && layer->paused;
    }

    float MusicController::getLayerVolume(std::string_view layerName) const
    {
        const LayerEntry* layer = findLayer(layerName);
        if (layer == nullptr)
        {
            return 0.0F;
        }

        if (const MusicInstance* instance = findInstance(layer->voice); instance != nullptr)
        {
            return instance->volume;
        }

        return layer->targetVolume;
    }

    MusicLayerState MusicController::getLayerState(std::string_view layerName) const
    {
        MusicLayerState state;
        state.name = std::string(layerName);

        if (const LayerEntry* layer = findLayer(layerName); layer != nullptr)
        {
            state.voice = layer->voice;
            state.targetVolume = layer->targetVolume;
            state.paused = layer->paused;
            state.active = layer->active && layer->voice.isValid();
        }

        return state;
    }

    void MusicController::setCategoryVolume(float volume)
    {
        categoryVolume = sanitizeVolume(volume);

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

        for (auto& [name, layer] : layers)
        {
            layer.voice = {};
            layer.active = false;
            layer.paused = false;
            layer.pauseWhenFaded = false;
        }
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
                instance.fadeElapsed = std::min(instance.fadeDuration, instance.fadeElapsed + deltaTime);

                const float t = instance.fadeElapsed / instance.fadeDuration;
                instance.volume = std::lerp(instance.fadeFrom, instance.fadeTo, t);

                backend.setVoiceVolume(instance.voice, instance.volume * categoryVolume);

                if (instance.fadeElapsed >= instance.fadeDuration)
                {
                    if (instance.stopWhenFaded)
                    {
                        backend.stop(instance.voice);
                        detachVoiceFromLayers(instance.voice);
                        it = activeMusic.erase(it);
                        continue;
                    }

                    if (LayerEntry* layer = findLayerByVoice(instance.voice); layer != nullptr && layer->pauseWhenFaded)
                    {
                        layer->pauseWhenFaded = false;
                        layer->paused = true;
                        backend.pause(instance.voice);
                    }
                }
            }

            ++it;
        }
    }
} // namespace engine::subsystems
