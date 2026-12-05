#include "subsystems/audio/AudioSubsystem.h"

#include "runtime/Scene.h"

namespace engine::subsystems
{
    AudioSubsystem::AudioSubsystem(
        platform::IAudioBackend& backend,
        assets::AssetManager& assets)
        : backend(backend)
        , assets(assets)
        , music(backend)
        , sfx(backend, 32)
    {
        categoryVolumes[AudioCategory::Master] = 1.0F;
        categoryVolumes[AudioCategory::Music] = 1.0F;
        categoryVolumes[AudioCategory::Sfx] = 1.0F;

        mutedCategories[AudioCategory::Master] = false;
        mutedCategories[AudioCategory::Music] = false;
        mutedCategories[AudioCategory::Sfx] = false;
    }

    void AudioSubsystem::update(
        float deltaTime,
        Scene& scene)
    {
        music.update(deltaTime);
        sfx.update(deltaTime);

        syncSources(scene);
    }

    void AudioSubsystem::stopAll()
    {
        music.stopAll();
        sfx.stopAll();
    }

    void AudioSubsystem::setCategoryVolume(
        AudioCategory category,
        float volume)
    {
        categoryVolumes[category] = volume;

        switch (category)
        {
        case AudioCategory::Music:
            music.setCategoryVolume(volume);
            break;

        case AudioCategory::Sfx:
            sfx.setCategoryVolume(volume);
            break;

        default:
            break;
        }
    }

    float AudioSubsystem::getCategoryVolume(
        AudioCategory category) const
    {
        if (auto it = categoryVolumes.find(category);
            it != categoryVolumes.end())
        {
            return it->second;
        }

        return 1.0F;
    }

    void AudioSubsystem::setCategoryMuted(
        AudioCategory category,
        bool muted)
    {
        mutedCategories[category] = muted;
    }

    bool AudioSubsystem::isCategoryMuted(
        AudioCategory category) const
    {
        if (auto it = mutedCategories.find(category);
            it != mutedCategories.end())
        {
            return it->second;
        }

        return false;
    }

    void AudioSubsystem::syncSources(Scene&)
    {
    }
}