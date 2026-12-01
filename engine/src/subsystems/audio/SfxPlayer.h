#pragma once

#include "subsystems/audio/ActiveSfx.h"
#include "platform/IAudioBackend.h"
#include "platform/IAudioClip.h"
#include "platform/VoiceHandle.h"

#include <cstddef>
#include <vector>

namespace engine::subsystems
{
    class SfxPlayer
    {
    public:
        SfxPlayer(platform::IAudioBackend& backend,
                  std::size_t maxVoices);

        [[nodiscard]] platform::VoiceHandle play(
            const platform::IAudioClip& clip,
            float volume,
            float pitch);

        void stop(platform::VoiceHandle voice);

        void stopAll();

        void setCategoryVolume(float volume);

        void update(float deltaTime);

    private:
        platform::IAudioBackend& backend;

        std::size_t maxVoices;
        float categoryVolume{1.0F};

        std::vector<ActiveSfx> activeSfx;
    };
}