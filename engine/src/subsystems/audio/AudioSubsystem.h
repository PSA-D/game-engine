#pragma once

#include "platform/VoiceHandle.h"
#include "runtime/AssetHandles.h"
#include "runtime/AudioCategory.h"
#include "runtime/EventBus.h"
#include "runtime/Subscription.h"
#include "subsystems/audio/MusicContext.h"
#include "subsystems/audio/MusicController.h"
#include "subsystems/audio/SfxPlayer.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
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
    class IAudioClip;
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
        void bindEventBus(EventBus& eventBus);
        void unbindEventBus() noexcept;

        void update(float deltaTime, Scene& scene);

        void play(AudioSource& source);
        void pause(AudioSource& source);
        void resume(AudioSource& source);
        void stop(AudioSource& source);

        void stopAll();

        // Onafhankelijke muzieklagen / overgangen via subsystem
        platform::VoiceHandle playMusicLayer(std::string_view layerName,
                                             const platform::IAudioClip& clip,
                                             float volume = 1.0F,
                                             bool loop = true,
                                             float fadeIn = 0.0F);
        void stopMusicLayer(std::string_view layerName, float fadeOut = 0.0F);
        void pauseMusicLayer(std::string_view layerName, float fadeOut = 0.0F);
        void resumeMusicLayer(std::string_view layerName, float fadeIn = 0.0F);
        void setMusicLayerVolume(std::string_view layerName, float volume, float fadeDuration = 0.0F);
        platform::VoiceHandle crossfadeMusicLayers(std::string_view fromLayer,
                                                   std::string_view toLayer,
                                                   const platform::IAudioClip& toClip,
                                                   float targetVolume,
                                                   float duration,
                                                   bool loop = true);

        // Contextafhankelijke muziek
        void configureMusicContext(MusicContext context, MusicContextProfile profile);
        void setMusicContext(MusicContext context, float transitionDuration = -1.0F);
        [[nodiscard]] MusicContext getMusicContext() const noexcept;

        void setCategoryVolume(AudioCategory category, float volume);
        [[nodiscard]] float getCategoryVolume(AudioCategory category) const;

        void setCategoryMuted(AudioCategory category, bool muted);
        [[nodiscard]] bool isCategoryMuted(AudioCategory category) const;

    private:
        void syncSources(Scene& scene);
        void applyMusicContext(MusicContext context, float overrideDuration);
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

        MusicContext currentContext{MusicContext::Exploration};
        std::unordered_map<MusicContext, MusicContextProfile> contextProfiles;
        Subscription contextSubscription;
    };
} // namespace engine::subsystems
