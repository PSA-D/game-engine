#pragma once

#include "AssetHandles.h"
#include "Component.h"
#include "PlaybackState.h"

#include <string>
#include <unordered_map>

namespace engine
{
    // Animator klasse om AnimationClips af te spelen.
    // Clips kunnen ook gepauzeerd en gestopt worden via code.
    // Alle clips worden in de `update()` methode doorgezet.
    class Animator : public Component
    {
    public:
        explicit Animator(GameObject& owner, float speed = 1.0f);

        // Geen kopieën
        Animator(const Animator& animator) = delete;
        Animator& operator=(const Animator& animator) = delete;

        // Speelt een animation clip af
        void play(const std::string& name);

        void pause();
        void resume();
        void stop();
        // Zodat de laatste frame zichtbaar blijft
        void finish();

        // Zet de volgende frame als de state PLAYING is
        void update(float dt);

        void addClip(std::string name, AnimationClipHandle clip);
        void removeClip(const std::string& name);
        void setPlaybackSpeed(float speed);

        // Checkt of de clip bestaat
        [[nodiscard]] bool hasClip(const std::string& name) const;
        [[nodiscard]] PlaybackState getPlaybackState() const;
        [[nodiscard]] AnimationClipHandle getCurrentClip() const;
        [[nodiscard]] const std::string& getCurrentClipName() const;
        [[nodiscard]] float getElapsedTime() const;

    private:
        std::string currentName;
        AnimationClipHandle currentClip;
        // Alle mogelijke clips
        std::unordered_map<std::string, AnimationClipHandle> clips;

        PlaybackState playbackState{PlaybackState::Stopped};
        float elapsedTime{0.0f};
        float playbackSpeed{1.0f};
    };
} // namespace engine
