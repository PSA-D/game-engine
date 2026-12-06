#pragma once

#include "../../../include/runtime/AudioCategory.h"
#include "subsystems/assets/AssetManager.h"
#include "subsystems/audio/MusicController.h"
#include "subsystems/audio/SfxPlayer.h"

#include <unordered_map>

namespace engine
{
    class Scene;
}

namespace engine::platform
{
    class IAudioBackend;
    struct VoiceHandle;
}

namespace engine::subsystems
{
    class AudioSubsystem
    {
    public:
        AudioSubsystem(
            platform::IAudioBackend& backend,
            assets::AssetManager& assets);

        void update(
            float deltaTime,
            Scene& scene);

        void stopAll();

        void setCategoryVolume(
            AudioCategory category,
            float volume);

        [[nodiscard]]
        float getCategoryVolume(
            AudioCategory category) const;

        void setCategoryMuted(
            AudioCategory category,
            bool muted);

        [[nodiscard]]
        bool isCategoryMuted(
            AudioCategory category) const;

    private:
        void syncSources(Scene& scene);

        platform::IAudioBackend& backend;
        assets::AssetManager& assets;

        MusicController music;
        SfxPlayer sfx;

        std::unordered_map<AudioCategory, float> categoryVolumes;
        std::unordered_map<AudioCategory, bool> mutedCategories;

        std::unordered_map<std::uint64_t,
                           platform::VoiceHandle>
            voiceBySource;
    };
}