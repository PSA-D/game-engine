#pragma once

#include "platform/VoiceHandle.h"
#include "runtime/AssetHandles.h"
#include "runtime/AudioCategory.h"
#include "subsystems/audio/MusicController.h"
#include "subsystems/audio/SfxPlayer.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <unordered_set>

namespace engine
{
    class AudioSource;
    class Scene;
} // namespace engine

namespace engine::platform
{
    class IAudioBackend;
} // namespace engine::platform

namespace engine::subsystems::assets
{
    class AssetManager;
} // namespace engine::subsystems::assets

namespace engine::subsystems
{
    class AudioSubsystem
    {
    public:
        AudioSubsystem() = default;
        AudioSubsystem(platform::IAudioBackend& backend, assets::AssetManager& assets, std::size_t maxSfxVoices = 32);

        void setBackend(platform::IAudioBackend* newBackend);
        void setAssetManager(assets::AssetManager* newAssets);

        void update(float deltaTime, std::vector<Scene*>& scenes);

        void play(AudioSource& source);
        void pause(AudioSource& source);
        void resume(AudioSource& source);
        void stop(AudioSource& source);

        void stopAll();

        void setCategoryVolume(AudioCategory category, float volume);
        [[nodiscard]] float getCategoryVolume(AudioCategory category) const;

        void setCategoryMuted(AudioCategory category, bool muted);
        [[nodiscard]] bool isCategoryMuted(AudioCategory category) const;

    private:
        void syncSources(const std::vector<Scene*>& scene);
        void syncSource(AudioSource& source);
        void stopAndResetAll();
        void pruneInactiveSources(const std::vector<std::uint64_t>& activeKeys);

        [[nodiscard]] float getEffectiveCategoryVolume(AudioCategory category) const;
        void applyCategoryVolumes();
        [[nodiscard]] static std::uint64_t makeSourceKey(const AudioSource& source);

        platform::IAudioBackend* backend{nullptr};
        assets::AssetManager* assets{nullptr};

        std::unique_ptr<MusicController> musicController;
        std::unique_ptr<SfxPlayer> sfxPlayer;

        std::size_t maxSfxVoices{32};
        std::unordered_map<std::uint64_t, platform::VoiceHandle> voiceBySource;
        std::unordered_set<std::uint64_t> awakeTriggeredSources;
        std::unordered_map<AudioCategory, float> categoryVolumes;
        std::unordered_map<AudioCategory, bool> mutedCategories;
        std::unordered_map<std::uint64_t, std::uint64_t> lastPlayedVersion;
    };
} // namespace engine::subsystems
