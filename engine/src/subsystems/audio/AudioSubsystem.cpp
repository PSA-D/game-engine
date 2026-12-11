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

    void AudioSubsystem::play(AudioSource& source)
    {
        if (!source.getAudioClip().isValid() || assets == nullptr || musicController == nullptr || sfxPlayer == nullptr)
        {
            source.setPlaybackState(PlaybackState::Stopped);
            return;
        }

        const std::uint64_t key = makeSourceKey(source);

        if (const auto existing = voiceBySource.find(key); existing != voiceBySource.end())
        {
            if (source.getCategory() == AudioCategory::Music)
            {
                musicController->stop(existing->second, 0.0F);
            }
            else if (source.getCategory() == AudioCategory::Sfx)
            {
                sfxPlayer->stop(existing->second);
            }
            voiceBySource.erase(existing);
        }

        auto& proxy = assets->getAudioClip(source.getAudioClip());
        const platform::IAudioClip& clip = proxy.getReal();

        if (source.getCategory() == AudioCategory::Music)
        {
            const platform::VoiceHandle voice = musicController->play(clip, source.isLooping(), 0.0F);
            musicController->setVolume(voice, source.getVolume());
            voiceBySource[key] = voice;
        }
        else if (source.getCategory() == AudioCategory::Sfx)
        {
            const platform::VoiceHandle voice = sfxPlayer->play(clip, source.getVolume(), 1.0F);
            voiceBySource[key] = voice;
        }

        lastPlayedVersion[key] = source.getPlayVersion();
        source.setPlaybackState(PlaybackState::Playing);
    }

    void AudioSubsystem::pause(AudioSource& source)
    {
        const std::uint64_t key = makeSourceKey(source);
        const auto it = voiceBySource.find(key);
        if (it != voiceBySource.end())
        {
            if (source.getCategory() == AudioCategory::Music)
            {
                if (musicController != nullptr)
                {
                    musicController->pause(it->second);
                }
            }
            else if (source.getCategory() == AudioCategory::Sfx)
            {
                if (sfxPlayer != nullptr)
                {
                    sfxPlayer->stop(it->second);
                }
                voiceBySource.erase(it);
            }
        }

        source.setPlaybackState(PlaybackState::Paused);
    }

    void AudioSubsystem::stop(AudioSource& source)
    {
        const std::uint64_t key = makeSourceKey(source);
        const auto it = voiceBySource.find(key);
        if (it != voiceBySource.end())
        {
            if (source.getCategory() == AudioCategory::Music)
            {
                if (musicController != nullptr)
                {
                    musicController->stop(it->second, 0.0F);
                }
            }
            else if (source.getCategory() == AudioCategory::Sfx)
            {
                if (sfxPlayer != nullptr)
                {
                    sfxPlayer->stop(it->second);
                }
            }
            voiceBySource.erase(it);
        }

        source.setPlaybackState(PlaybackState::Stopped);
    }

    void AudioSubsystem::stopAll()
    {
        if (musicController != nullptr)
        {
            musicController->stopAll();
        }
        if (sfxPlayer != nullptr)
        {
            sfxPlayer->stopAll();
        }
        voiceBySource.clear();
    }

    void AudioSubsystem::setCategoryVolume(AudioCategory category, float volume)
    {
        categoryVolumes[category] = std::clamp(volume, 0.0F, 1.0F);
        applyCategoryVolumes();
    }

    float AudioSubsystem::getCategoryVolume(AudioCategory category) const
    {
        const auto it = categoryVolumes.find(category);
        return (it != categoryVolumes.end()) ? it->second : 1.0F;
    }

    void AudioSubsystem::setCategoryMuted(AudioCategory category, bool muted)
    {
        mutedCategories[category] = muted;
        applyCategoryVolumes();
    }

    bool AudioSubsystem::isCategoryMuted(AudioCategory category) const
    {
        const auto it = mutedCategories.find(category);
        return (it != mutedCategories.end()) ? it->second : false;
    }

    void AudioSubsystem::syncSources(Scene& scene)
    {
        if (scene.getActiveLevel() == nullptr)
        {
            if (musicController != nullptr)
            {
                musicController->stopAll();
            }
            if (sfxPlayer != nullptr)
            {
                sfxPlayer->stopAll();
            }
            voiceBySource.clear();
            awakeTriggeredSources.clear();
            lastPlayedVersion.clear();
            return;
        }

        const std::vector<AudioSource*> sources = scene.findComponents<AudioSource>();

        std::unordered_set<std::uint64_t> activeKeys;
        activeKeys.reserve(sources.size());

        for (AudioSource* source : sources)
        {
            if (source == nullptr)
            {
                continue;
            }

            const std::uint64_t key = makeSourceKey(*source);
            activeKeys.insert(key);

            const bool hasVoice = voiceBySource.contains(key);
            const bool versionChanged = lastPlayedVersion[key] != source->getPlayVersion();

            if (source->isPlayOnAwake() && !awakeTriggeredSources.contains(key) && source->getAudioClip().isValid())
            {
                awakeTriggeredSources.insert(key);
                source->play(source->isLooping());
                play(*source);
            }
            else if (source->isPlaying() && (!hasVoice || versionChanged))
            {
                play(*source);
            }
            else if (source->isPaused() && hasVoice && source->getCategory() == AudioCategory::Music)
            {
                if (musicController != nullptr)
                {
                    musicController->pause(voiceBySource[key]);
                }
            }
            else if (source->isStopped() && hasVoice)
            {
                stop(*source);
            }
        }

        for (auto it = voiceBySource.begin(); it != voiceBySource.end();)
        {
            if (!activeKeys.contains(it->first))
            {
                if (musicController != nullptr)
                {
                    musicController->stop(it->second, 0.0F);
                }
                if (sfxPlayer != nullptr)
                {
                    sfxPlayer->stop(it->second);
                }
                it = voiceBySource.erase(it);
            }
            else
            {
                ++it;
            }
        }

        for (auto it = awakeTriggeredSources.begin(); it != awakeTriggeredSources.end();)
        {
            if (!activeKeys.contains(*it))
            {
                it = awakeTriggeredSources.erase(it);
            }
            else
            {
                ++it;
            }
        }

        for (auto it = lastPlayedVersion.begin(); it != lastPlayedVersion.end();)
        {
            if (!activeKeys.contains(it->first))
            {
                it = lastPlayedVersion.erase(it);
            }
            else
            {
                ++it;
            }
        }
    }

    float AudioSubsystem::getEffectiveCategoryVolume(AudioCategory category) const
    {
        if (isCategoryMuted(AudioCategory::Master) || isCategoryMuted(category))
        {
            return 0.0F;
        }

        const float master = getCategoryVolume(AudioCategory::Master);
        const float cat = (category == AudioCategory::Master) ? 1.0F : getCategoryVolume(category);
        return master * cat;
    }

    void AudioSubsystem::applyCategoryVolumes()
    {
        if (musicController != nullptr)
        {
            musicController->setCategoryVolume(getEffectiveCategoryVolume(AudioCategory::Music));
        }
        if (sfxPlayer != nullptr)
        {
            sfxPlayer->setCategoryVolume(getEffectiveCategoryVolume(AudioCategory::Sfx));
        }
    }

    std::uint64_t AudioSubsystem::makeSourceKey(const AudioSource& source)
    {
        return static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(&source));
    }
} // namespace engine::subsystems
