#pragma once

#include "platform/IAudioBackend.h"
#include "platform/IAudioClip.h"
#include "platform/VoiceHandle.h"
#include "subsystems/audio/MusicInstance.h"

#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace engine::subsystems
{
    struct MusicLayerState
    {
        std::string name;
        platform::VoiceHandle voice{};
        float targetVolume{1.0F};
        bool paused{false};
        bool active{false};
    };

    class MusicController
    {
    public:
        explicit MusicController(platform::IAudioBackend& backend);

        // Bestaande voice-gebaseerde API
        [[nodiscard]] platform::VoiceHandle play(const platform::IAudioClip& clip, bool loop, float fadeIn);

        void stop(platform::VoiceHandle voice, float fadeOut);

        void pause(platform::VoiceHandle voice);
        void resume(platform::VoiceHandle voice);

        void setVolume(platform::VoiceHandle voice, float volume);

        void fadeTo(platform::VoiceHandle voice, float targetVolume, float duration);

        // Onafhankelijke muzieklagen / tracks & overgangen
        platform::VoiceHandle playLayer(std::string_view layerName,
                                        const platform::IAudioClip& clip,
                                        float volume = 1.0F,
                                        bool loop = true,
                                        float fadeIn = 0.0F);

        void stopLayer(std::string_view layerName, float fadeOut = 0.0F);
        void pauseLayer(std::string_view layerName, float fadeOut = 0.0F);
        void resumeLayer(std::string_view layerName, float fadeIn = 0.0F);
        void setLayerVolume(std::string_view layerName, float volume, float fadeDuration = 0.0F);

        platform::VoiceHandle crossfade(std::string_view fromLayer,
                                        std::string_view toLayer,
                                        const platform::IAudioClip& toClip,
                                        float targetVolume,
                                        float duration,
                                        bool loop = true);

        [[nodiscard]] bool hasLayer(std::string_view layerName) const;
        [[nodiscard]] bool isLayerPaused(std::string_view layerName) const;
        [[nodiscard]] float getLayerVolume(std::string_view layerName) const;
        [[nodiscard]] MusicLayerState getLayerState(std::string_view layerName) const;

        void setCategoryVolume(float volume);

        void stopAll();

        void update(float deltaTime);

    private:
        struct LayerEntry
        {
            std::string name;
            platform::VoiceHandle voice{};
            float targetVolume{1.0F};
            bool paused{false};
            bool active{false};
            bool pauseWhenFaded{false};
            float resumeTargetVolume{1.0F};
            float resumeFadeDuration{0.0F};
        };

        [[nodiscard]] MusicInstance* findInstance(platform::VoiceHandle voice);
        [[nodiscard]] const MusicInstance* findInstance(platform::VoiceHandle voice) const;
        [[nodiscard]] LayerEntry* findLayer(std::string_view layerName);
        [[nodiscard]] const LayerEntry* findLayer(std::string_view layerName) const;
        [[nodiscard]] LayerEntry* findLayerByVoice(platform::VoiceHandle voice);

        void detachVoiceFromLayers(platform::VoiceHandle voice);

        platform::IAudioBackend& backend;

        float categoryVolume{1.0F};

        std::vector<MusicInstance> activeMusic;
        std::unordered_map<std::string, LayerEntry> layers;
    };
} // namespace engine::subsystems
