#pragma once

#include "runtime/AssetHandles.h"
#include "runtime/AudioCategory.h"
#include "runtime/Component.h"
#include "runtime/PlaybackState.h"

namespace engine
{
    class GameObject;

    class AudioSource final : public Component
    {
    public:
        explicit AudioSource(GameObject& owner);

        [[nodiscard]] const AudioClipHandle& getAudioClip() const;
        void setAudioClip(const AudioClipHandle& clip);

        [[nodiscard]] float getVolume() const;
        void setVolume(float newVolume);

        [[nodiscard]] bool isLooping() const;
        void setLooping(bool shouldLoop);

        [[nodiscard]] bool isSpatial() const;
        void setSpatial(bool isSpatialSource);

        [[nodiscard]] PlaybackState getPlaybackState() const;
        void setPlaybackState(PlaybackState newState);

        [[nodiscard]] bool isPlayOnAwake() const;
        void setPlayOnAwake(bool PlayOnAwake);

        [[nodiscard]] AudioCategory getCategory() const;
        void setCategory(AudioCategory category);

        [[nodiscard]] std::uint64_t getPlayVersion() const noexcept
        {
            return playVersion;
        }

        [[nodiscard]] bool isPlaying() const;
        [[nodiscard]] bool isPaused() const;
        [[nodiscard]] bool isStopped() const;

        void play(bool shouldLoop = false);
        void pause();
        void stop();

    private:
        AudioClipHandle audioClip{};

        float volume{1.0F};

        bool loop{false};
        bool spatial{false};
        bool playOnAwake{false};
        std::uint64_t playVersion{0};

        PlaybackState playbackState{PlaybackState::Stopped};
        AudioCategory category{AudioCategory::Sfx};
    };
} // namespace engine
