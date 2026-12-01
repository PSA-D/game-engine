#pragma once

#include "assets/AudioClipHandle.h"

namespace engine
{
    class AudioSource
    {
    public:
        [[nodiscard]] const engine::assets::AudioClipHandle& getAudioClip() const;
        void setAudioClip(const engine::assets::AudioClipHandle& clip);

        [[nodiscard]] float getVolume() const;
        void setVolume(float newVolume);

        [[nodiscard]] bool isLooping() const;
        [[nodiscard]] bool isSpatial() const;

        [[nodiscard]] bool isPlayRequested() const;

        void play(bool shouldLoop = false);
        void pause();
        void stop();

    private:
        engine::assets::AudioClipHandle audioClip;

        float volume{1.0F};

        bool loop{false};
        bool spatial{false};

        bool playRequested{false};
    };
}