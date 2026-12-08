#include "subsystems/audio/AudioSubsystem.h"

#include "platform/IAudioBackend.h"
#include "platform/IAudioClip.h"
#include "runtime/AudioSource.h"
#include "runtime/PlaybackState.h"
#include "runtime/Scene.h"
#include "subsystems/assets/AssetManager.h"
#include "subsystems/assets/AudioClipProxy.h"

#include <algorithm>
#include <cstdint>
#include <utility>

namespace engine::subsystems
{
    AudioSubsystem::AudioSubsystem(platform::IAudioBackend& backendRef,
                                   assets::AssetManager& assetsRef,
                                   std::size_t maxVoices)
        : backend{&backendRef}
        , assets{&assetsRef}
        , musicController{std::make_unique<MusicController>(backendRef)}
        , sfxPlayer{std::make_unique<SfxPlayer>(backendRef, maxVoices)}
        , maxSfxVoices{maxVoices}
    {
        categoryVolumes[AudioCategory::Master] = 1.0F;
        categoryVolumes[AudioCategory::Music] = 1.0F;
        categoryVolumes[AudioCategory::Sfx] = 1.0F;

        mutedCategories[AudioCategory::Master] = false;
        mutedCategories[AudioCategory::Music] = false;
        mutedCategories[AudioCategory::Sfx] = false;

        applyCategoryVolumes();
    }

    void AudioSubsystem::setBackend(platform::IAudioBackend* newBackend)
    {
        backend = newBackend;
        if (backend != nullptr)
        {
            musicController = std::make_unique<MusicController>(*backend);
            sfxPlayer = std::make_unique<SfxPlayer>(*backend, maxSfxVoices);
            applyCategoryVolumes();
        }
        else
        {
            musicController.reset();
            sfxPlayer.reset();
            voiceBySource.clear();
        }
    }

    void AudioSubsystem::setAssetManager(assets::AssetManager* newAssets)
    {
        assets = newAssets;
    }

    void AudioSubsystem::bindEventBus(EventBus& eventBus)
    {
        contextSubscription = eventBus.subscribe<MusicContextChanged>(
            [this](const MusicContextChanged& event) { setMusicContext(event.context, event.transitionDuration); });
    }

    void AudioSubsystem::update(float deltaTime, Scene& scene)
    {
        syncSources(scene);
        if (musicController != nullptr)
        {
            musicController->update(deltaTime);
        }
        if (sfxPlayer != nullptr)
        {
            sfxPlayer->update(deltaTime);
        }
    }

    // ... bestaande play, pause, stop, stopAll, category-methodes, syncSources, etc. ...

    platform::VoiceHandle AudioSubsystem::playMusicLayer(std::string_view layerName,
                                                       const platform::IAudioClip& clip,
                                                       float volume,
                                                       bool loop,
                                                       float fadeIn)
    {
        if (musicController == nullptr)
        {
            return {};
        }
        return musicController->playLayer(layerName, clip, volume, loop, fadeIn);
    }

    void AudioSubsystem::stopMusicLayer(std::string_view layerName, float fadeOut)
    {
        if (musicController != nullptr)
        {
            musicController->stopLayer(layerName, fadeOut);
        }
    }

    void AudioSubsystem::pauseMusicLayer(std::string_view layerName, float fadeOut)
    {
        if (musicController != nullptr)
        {
            musicController->pauseLayer(layerName, fadeOut);
        }
    }

    void AudioSubsystem::resumeMusicLayer(std::string_view layerName, float fadeIn)
    {
        if (musicController != nullptr)
        {
            musicController->resumeLayer(layerName, fadeIn);
        }
    }

    void AudioSubsystem::setMusicLayerVolume(std::string_view layerName, float volume, float fadeDuration)
    {
        if (musicController != nullptr)
        {
            musicController->setLayerVolume(layerName, volume, fadeDuration);
        }
    }

    platform::VoiceHandle AudioSubsystem::crossfadeMusicLayers(std::string_view fromLayer,
                                                             std::string_view toLayer,
                                                             const platform::IAudioClip& toClip,
                                                             float targetVolume,
                                                             float duration,
                                                             bool loop)
    {
        if (musicController == nullptr)
        {
            return {};
        }
        return musicController->crossfade(fromLayer, toLayer, toClip, targetVolume, duration, loop);
    }

    void AudioSubsystem::configureMusicContext(MusicContext context, MusicContextProfile profile)
    {
        contextProfiles[context] = std::move(profile);
    }

    void AudioSubsystem::setMusicContext(MusicContext context, float transitionDuration)
    {
        currentContext = context;
        applyMusicContext(context, transitionDuration);
    }

    MusicContext AudioSubsystem::getMusicContext() const noexcept
    {
        return currentContext;
    }

    void AudioSubsystem::applyMusicContext(MusicContext context, float overrideDuration)
    {
        if (musicController == nullptr)
        {
            return;
        }

        const auto it = contextProfiles.find(context);
        if (it == contextProfiles.end())
        {
            return;
        }

        const MusicContextProfile& profile = it->second;
        const float duration = (overrideDuration >= 0.0F) ? overrideDuration : profile.transitionDuration;

        for (const auto& [layerName, target] : profile.layerTargets)
        {
            if (target.stopIfZero && target.volume <= 0.0F)
            {
                musicController->stopLayer(layerName, duration);
            }
            else if (musicController->hasLayer(layerName))
            {
                if (musicController->isLayerPaused(layerName) && target.volume > 0.0F)
                {
                    musicController->resumeLayer(layerName, duration);
                    musicController->setLayerVolume(layerName, target.volume, duration);
                }
                else
                {
                    musicController->setLayerVolume(layerName, target.volume, duration);
                }
            }
        }
    }
} // namespace engine::subsystems