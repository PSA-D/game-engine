#pragma once

#include "AssetHandles.h"
#include "Component.h"
#include "PlaybackState.h"

#include <vector>

namespace engine
{
    class Animator : public Component
    {
    public:
        void play(AnimationClipHandle clip);
        void pause();
        void resume();
        void stop();
        // Zodat de laatste frame zichtbaar blijft
        void finish();

        void update(float dt);
        void setPlaybackSpeed(float speed);

        [[nodiscard]] PlaybackState getPlaybackState() const;
        [[nodiscard]] AnimationClipHandle getCurrentClip() const;
        [[nodiscard]] float getElapsedTime() const;

    private:
        std::vector<AnimationClipHandle> clips;
        AnimationClipHandle currentClip;
        PlaybackState playbackState{};
        float elapsedTime{0.0f};
        float playbackSpeed{1.0f};
    };
} // namespace engine
