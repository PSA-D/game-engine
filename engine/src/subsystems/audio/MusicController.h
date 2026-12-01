#pragma once

#include "platform/IAudioBackend.h"
#include "platform/IAudioClip.h"
#include "platform/VoiceHandle.h"
#include "subsystems/audio/MusicInstance.h"

#include <vector>

namespace engine::subsystems
{
    class MusicController
    {
    public:
        explicit MusicController(platform::IAudioBackend& backend);

        [[nodiscard]] platform::VoiceHandle play(
            const platform::IAudioClip& clip,
            bool loop,
            float fadeIn);

        void stop(platform::VoiceHandle voice, float fadeOut);

        void pause(platform::VoiceHandle voice);
        void resume(platform::VoiceHandle voice);

        void setVolume(platform::VoiceHandle voice, float volume);

        void fadeTo(
            platform::VoiceHandle voice,
            float targetVolume,
            float duration);

        void setCategoryVolume(float volume);

        void stopAll();

        void update(float deltaTime);

    private:
        [[nodiscard]] MusicInstance* findInstance(platform::VoiceHandle voice);

        platform::IAudioBackend& backend;

        float categoryVolume{1.0F};

        std::vector<MusicInstance> activeMusic;
    };
}