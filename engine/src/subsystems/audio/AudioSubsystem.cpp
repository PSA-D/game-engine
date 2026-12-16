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

    void AudioSubsystem::update(float deltaTime, std::vector<Scene*>& scenes)
    {
        syncSources(scenes);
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

    void AudioSubsystem::resume(AudioSource& source)
    {
        if (source.getPlaybackState() != PlaybackState::Paused)
        {
            return;
        }

        const std::uint64_t key = makeSourceKey(source);
        const auto it = voiceBySource.find(key);

        if (source.getCategory() == AudioCategory::Music && it != voiceBySource.end())
        {
            if (musicController != nullptr)
            {
                musicController->resume(it->second);
                musicController->setVolume(it->second, source.getVolume());
            }

            lastPlayedVersion[key] = source.getPlayVersion();
            source.setPlaybackState(PlaybackState::Playing);
            return;
        }

        play(source);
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

    void AudioSubsystem::syncSources(const std::vector<Scene*>& scenes)
    {
        for (Scene* scene : scenes)
        {
            if (scene == nullptr)
            {
                continue;
            }

            if (scene->getActiveLevel() == nullptr)
            {
                stopAndResetAll();
                return;
            }

            const std::vector<AudioSource*> sources = scene->findComponents<AudioSource>();

            std::vector<std::uint64_t> activeKeys;
            activeKeys.reserve(sources.size());

            for (AudioSource* source : sources)
            {
                if (source != nullptr)
                {
                    activeKeys.push_back(makeSourceKey(*source));
                    syncSource(*source);
                }
            }

            pruneInactiveSources(activeKeys);
        }
    }

    void AudioSubsystem::stopAndResetAll()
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
    }

    void AudioSubsystem::syncSource(AudioSource& source)
    {
        const std::uint64_t key = makeSourceKey(source);
        const bool hasVoice = voiceBySource.contains(key);
        const bool versionChanged = lastPlayedVersion[key] != source.getPlayVersion();

        if (source.isPlayOnAwake() && !awakeTriggeredSources.contains(key) && source.getAudioClip().isValid())
        {
            awakeTriggeredSources.insert(key);
            source.play(source.isLooping());
            play(source);
        }
        else if (source.isPlaying() && (!hasVoice || versionChanged))
        {
            play(source);
        }
        else if (source.isPaused() && hasVoice)
        {
            pause(source);
        }
        else if (source.isStopped() && hasVoice)
        {
            stop(source);
        }
    }

    void AudioSubsystem::pruneInactiveSources(const std::vector<std::uint64_t>& activeKeys)
    {
        const auto isActive = [&activeKeys](std::uint64_t key)
        { return std::find(activeKeys.begin(), activeKeys.end(), key) != activeKeys.end(); };

        std::erase_if(voiceBySource,
                      [this, &isActive](const auto& entry)
                      {
                          if (isActive(entry.first))
                          {
                              return false;
                          }

                          if (musicController != nullptr)
                          {
                              musicController->stop(entry.second, 0.0F);
                          }
                          if (sfxPlayer != nullptr)
                          {
                              sfxPlayer->stop(entry.second);
                          }
                          return true;
                      });

        std::erase_if(awakeTriggeredSources, [&isActive](std::uint64_t key) { return !isActive(key); });
        std::erase_if(lastPlayedVersion, [&isActive](const auto& entry) { return !isActive(entry.first); });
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
        return reinterpret_cast<std::uintptr_t>(&source);
    }
} // namespace engine::subsystems
