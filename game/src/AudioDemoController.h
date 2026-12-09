#pragma once

#include "DemoAudioConfig.h"
#include "runtime/AudioSource.h"
#include "runtime/BehaviourScript.h"
#include "runtime/GameObject.h"
#include "runtime/IKeyListener.h"
#include "runtime/Level.h"
#include "runtime/SceneManager.h"

#include <array>
#include <chrono>
#include <cstddef>

namespace demo
{
    class AudioDemoController final : public engine::IKeyListener, public engine::BehaviourScript
    {
    public:
        AudioDemoController(engine::GameObject& owner,
                            engine::Scene& sceneRef,
                            engine::Level& level1Ref,
                            engine::Level& level2Ref,
                            engine::AudioSource& level1MusicRef,
                            engine::AudioSource& level2MusicRef,
                            engine::AudioSource& extraMusicRef,
                            engine::AudioSource& layerBaseRef,
                            engine::AudioSource& layerPercRef,
                            engine::AudioSource& layerSynthRef,
                            engine::AudioSource& sfxSlashRef,
                            engine::AudioSource& sfxCoinRef);

        void onUpdate() override;
        void onKeyDown(engine::KeyCode key) override;
        void onKeyUp(engine::KeyCode key) override;

    private:
        static void printControls();
        static void adjustCategoryVolume(engine::AudioCategory category, float delta);
        static void toggleMute(engine::AudioCategory category, const char* label);
        static void toggleMusicSource(engine::AudioSource& source, const char* label);

        void startFade(engine::AudioSource& source,
                       float startVol,
                       float endVol,
                       float durationSec,
                       bool stopAtEnd,
                       bool startPlaybackIfNeeded);
        void updateFades(float dt);
        void triggerActiveTrackFade();
        void triggerLevelCrossfade();

        void setLayerState(std::size_t index, bool layerEnabled, float targetVol, bool smoothFade);
        void toggleLayer(std::size_t index);
        void adjustSelectedLayerVolume(float delta);

        void applyContextMusic(GameContext nextContext, bool logChange);
        void activateLevelSoundtrack(bool toLevelOne);
        void switchLevel(bool toLevelOne);
        void stopAllDemoAudio();
        void printAudioStatus() const;

        engine::Scene& scene_;
        engine::Level& level1_;
        engine::Level& level2_;
        engine::AudioSource& level1Music_;
        engine::AudioSource& level2Music_;
        engine::AudioSource& extraMusic_;
        std::array<MusicLayerState, 3> layers_;
        engine::AudioSource& sfxSlash_;
        engine::AudioSource& sfxCoin_;

        GameContext context_{GameContext::Exploration};
        bool activeLevelIsOne_{true};
        std::size_t selectedLayerIndex_{0};
        std::array<FadeJob, 6> fades_{};
        std::chrono::steady_clock::time_point lastFrameTime_;
    };
} // namespace demo