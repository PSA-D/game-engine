#pragma once

#include "assets/AudioClipHandle.h"
#include "runtime/PlaybackState.h"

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
        void setLooping(bool shouldLoop);

        [[nodiscard]] bool isSpatial() const;
        void setSpatial(bool isSpatialSource);

        [[nodiscard]] PlaybackState getPlaybackState() const;
        void setPlaybackState(PlaybackState newState);

        [[nodiscard]] bool isPlayOnAwake() const;
        void setPlayOnAwake(bool enabled);

        [[nodiscard]] bool isPlaying() const;
        [[nodiscard]] bool isPaused() const;
        [[nodiscard]] bool isStopped() const;

        void play(bool shouldLoop = false);
        void pause();
        void stop();

    private:
        engine::assets::AudioClipHandle audioClip;

        float volume{1.0F};

        bool loop{false};
        bool spatial{false};
        bool playOnAwake{false};

        PlaybackState playbackState{PlaybackState::Stopped};
    };
}