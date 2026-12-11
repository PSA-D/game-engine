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
                            engine::AudioSource& l1ExtraMusicRef,
                            engine::AudioSource& l2ExtraMusicRef,
                            engine::AudioSource& l1ContextMusicRef,
                            engine::AudioSource& l2ContextMusicRef,
                            engine::AudioSource& l1LayerBaseRef,
                            engine::AudioSource& l1LayerPercRef,
                            engine::AudioSource& l1LayerSynthRef,
                            engine::AudioSource& l2LayerBaseRef,
                            engine::AudioSource& l2LayerPercRef,
                            engine::AudioSource& l2LayerSynthRef,
                            engine::AudioSource& l1SfxSlashRef,
                            engine::AudioSource& l1SfxCoinRef,
                            engine::AudioSource& l2SfxSlashRef,
                            engine::AudioSource& l2SfxCoinRef);

        void onUpdate() override;
        void onKeyDown(engine::KeyCode key) override;
        void onKeyUp(engine::KeyCode key) override;

    private:
        struct LevelAudioSet
        {
            engine::AudioSource* extraMusic{nullptr};
            engine::AudioSource* contextMusic{nullptr};
            std::array<engine::AudioSource*, 3> layerSources{{nullptr, nullptr, nullptr}};
            engine::AudioSource* sfxSlash{nullptr};
            engine::AudioSource* sfxCoin{nullptr};
        };

        [[nodiscard]] LevelAudioSet& activeLevelAudio();
        [[nodiscard]] const LevelAudioSet& activeLevelAudio() const;
        [[nodiscard]] engine::AudioSource& layerSource(std::size_t index);
        [[nodiscard]] const engine::AudioSource& layerSource(std::size_t index) const;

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

        LevelAudioSet level1Audio_{};
        LevelAudioSet level2Audio_{};
        std::array<MusicLayerState, 3> layers_;

        GameContext context_{GameContext::Exploration};
        bool activeLevelIsOne_{true};
        std::size_t selectedLayerIndex_{0};
        std::array<FadeJob, 6> fades_{};
        std::chrono::steady_clock::time_point lastFrameTime_;
    };
} // namespace demo