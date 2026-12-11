#include "AudioDemoController.h"

#include "facades/AudioFacade.h"
#include "facades/InputFacade.h"
#include "runtime/AudioCategory.h"

#include <algorithm>
#include <iomanip>
#include <iostream>

namespace demo
{
    AudioDemoController::AudioDemoController(engine::GameObject& owner,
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
                                           engine::AudioSource& l2SfxCoinRef)
        : BehaviourScript(owner)
        , scene_(sceneRef)
        , level1_(level1Ref)
        , level2_(level2Ref)
        , level1Music_(level1MusicRef)
        , level2Music_(level2MusicRef)
        , layers_{{
              MusicLayerState{l1LayerBaseRef, "Layer1-Base", false, 0.8F, 0.0F},
              MusicLayerState{l1LayerPercRef, "Layer2-Perc", false, 0.7F, 0.0F},
              MusicLayerState{l1LayerSynthRef, "Layer3-Synth", false, 0.7F, 0.0F},
          }}
        , lastFrameTime_(std::chrono::steady_clock::now())
    {
        level1Audio_.extraMusic = &l1ExtraMusicRef;
        level1Audio_.contextMusic = &l1ContextMusicRef;
        level1Audio_.layerSources = {&l1LayerBaseRef, &l1LayerPercRef, &l1LayerSynthRef};
        level1Audio_.sfxSlash = &l1SfxSlashRef;
        level1Audio_.sfxCoin = &l1SfxCoinRef;

        level2Audio_.extraMusic = &l2ExtraMusicRef;
        level2Audio_.contextMusic = &l2ContextMusicRef;
        level2Audio_.layerSources = {&l2LayerBaseRef, &l2LayerPercRef, &l2LayerSynthRef};
        level2Audio_.sfxSlash = &l2SfxSlashRef;
        level2Audio_.sfxCoin = &l2SfxCoinRef;

        printControls();
        activateLevelSoundtrack(true);
        printAudioStatus();
    }

    AudioDemoController::LevelAudioSet& AudioDemoController::activeLevelAudio()
    {
        return activeLevelIsOne_ ? level1Audio_ : level2Audio_;
    }

    const AudioDemoController::LevelAudioSet& AudioDemoController::activeLevelAudio() const
    {
        return activeLevelIsOne_ ? level1Audio_ : level2Audio_;
    }

    engine::AudioSource& AudioDemoController::layerSource(std::size_t index)
    {
        engine::AudioSource* ptr = activeLevelAudio().layerSources[index];
        return (ptr != nullptr) ? *ptr : layers_[index].source;
    }

    const engine::AudioSource& AudioDemoController::layerSource(std::size_t index) const
    {
        const engine::AudioSource* ptr = activeLevelAudio().layerSources[index];
        return (ptr != nullptr) ? *ptr : layers_[index].source;
    }

    void AudioDemoController::onUpdate()
    {
        const auto now = std::chrono::steady_clock::now();
        const float dt = std::clamp(std::chrono::duration<float>(now - lastFrameTime_).count(), 0.0F, 0.25F);
        lastFrameTime_ = now;

        if (engine::InputFacade::getKey(engine::KeyCode::Left))
        {
            std::cout << "Moving to the left\n";
        }
        if (engine::InputFacade::getKey(engine::KeyCode::Right))
        {
            std::cout << "Moving to the right\n";
        }
        if (engine::InputFacade::getKey(engine::KeyCode::Up))
        {
            std::cout << "Moving up\n";
        }
        if (engine::InputFacade::getKey(engine::KeyCode::Down))
        {
            std::cout << "Moving down\n";
        }

        updateFades(dt);
    }

    void AudioDemoController::onKeyDown(engine::KeyCode key)
    {
        auto& audioSet = activeLevelAudio();

        switch (key)
        {
            case engine::KeyCode::Space:
                std::cout << "Jump started\n";
                if (audioSet.sfxSlash != nullptr)
                {
                    audioSet.sfxSlash->play(false);
                }
                break;

            // Task 1: SFX & music channels
            case engine::KeyCode::Num1:
                std::cout << "[SFX] Channel 1 -> " << SFX_SLASH_ASSET << '\n';
                if (audioSet.sfxSlash != nullptr)
                {
                    audioSet.sfxSlash->play(false);
                }
                break;
            case engine::KeyCode::Num2:
                std::cout << "[SFX] Channel 2 -> " << SFX_COIN_ASSET << '\n';
                if (audioSet.sfxCoin != nullptr)
                {
                    audioSet.sfxCoin->play(false);
                }
                break;
            case engine::KeyCode::Num3:
                if (audioSet.extraMusic != nullptr)
                {
                    toggleMusicSource(*audioSet.extraMusic, "ExtraMusic (sample3.ogg)");
                }
                printAudioStatus();
                break;
            case engine::KeyCode::Num4:
                if (audioSet.contextMusic != nullptr)
                {
                    audioSet.contextMusic->stop();
                }
                toggleMusicSource(activeLevelIsOne_ ? level1Music_ : level2Music_, "ActiveLevelMusic");
                printAudioStatus();
                break;

            // Task 1: Level switching + level soundtrack
            case engine::KeyCode::F1:
                switchLevel(true);
                break;
            case engine::KeyCode::F2:
                switchLevel(false);
                break;

            // Task 1: Category volume & mute
            case engine::KeyCode::Q:
                adjustCategoryVolume(engine::AudioCategory::Music, -VOLUME_STEP);
                printAudioStatus();
                break;
            case engine::KeyCode::E:
                adjustCategoryVolume(engine::AudioCategory::Music, VOLUME_STEP);
                printAudioStatus();
                break;
            case engine::KeyCode::M:
                toggleMute(engine::AudioCategory::Music, "Music");
                printAudioStatus();
                break;
            case engine::KeyCode::Z:
                adjustCategoryVolume(engine::AudioCategory::Sfx, -VOLUME_STEP);
                printAudioStatus();
                break;
            case engine::KeyCode::C:
                adjustCategoryVolume(engine::AudioCategory::Sfx, VOLUME_STEP);
                printAudioStatus();
                break;
            case engine::KeyCode::N:
                toggleMute(engine::AudioCategory::Sfx, "Sfx");
                printAudioStatus();
                break;

            // Task 2: Independent music layers
            case engine::KeyCode::Num5:
                toggleLayer(0);
                printAudioStatus();
                break;
            case engine::KeyCode::Num6:
                toggleLayer(1);
                printAudioStatus();
                break;
            case engine::KeyCode::Num7:
                toggleLayer(2);
                printAudioStatus();
                break;
            case engine::KeyCode::Num8:
                selectedLayerIndex_ = (selectedLayerIndex_ + 1) % layers_.size();
                std::cout << "[Layers] Selected " << layers_[selectedLayerIndex_].name << '\n';
                printAudioStatus();
                break;
            case engine::KeyCode::B:
                adjustSelectedLayerVolume(-VOLUME_STEP);
                printAudioStatus();
                break;
            case engine::KeyCode::G:
                adjustSelectedLayerVolume(VOLUME_STEP);
                printAudioStatus();
                break;

            // Task 2: Code-driven fade & crossfade
            case engine::KeyCode::F:
                triggerActiveTrackFade();
                printAudioStatus();
                break;
            case engine::KeyCode::K:
                triggerLevelCrossfade();
                printAudioStatus();
                break;

            // Task 2: Game context switching (F3 reserved for debug)
            case engine::KeyCode::F4:
                applyContextMusic(GameContext::Exploration, true);
                printAudioStatus();
                break;
            case engine::KeyCode::F5:
                applyContextMusic(GameContext::Combat, true);
                printAudioStatus();
                break;
            case engine::KeyCode::F6:
                applyContextMusic(GameContext::SafeZone, true);
                printAudioStatus();
                break;

            // Reset & stop all
            case engine::KeyCode::R:
                engine::AudioFacade::setMuted(engine::AudioCategory::Music, false);
                engine::AudioFacade::setMuted(engine::AudioCategory::Sfx, false);
                engine::AudioFacade::setVolume(engine::AudioCategory::Music, DEFAULT_MUSIC_VOLUME);
                engine::AudioFacade::setVolume(engine::AudioCategory::Sfx, DEFAULT_SFX_VOLUME);
                std::cout << "[Audio] Reset category volumes and unmuted\n";
                printAudioStatus();
                break;
            case engine::KeyCode::X:
                stopAllDemoAudio();
                std::cout << "[Audio] Stopped all audio\n";
                printAudioStatus();
                break;

            default:
                break;
        }
    }

    void AudioDemoController::onKeyUp(engine::KeyCode key)
    {
        if (key == engine::KeyCode::Space)
        {
            std::cout << "Jump ended\n";
        }
    }

    void AudioDemoController::printControls()
    {
        std::cout << "\n=== Audio Demo Controls (Task 1 + Task 2) ===\n"
                  << "  F1 / F2       : Switch Level1 / Level2 + soundtrack\n"
                  << "  1 / 2         : Play SFX 1 (slash) / SFX 2 (coin)\n"
                  << "  3 / 4         : Toggle extra music / active level soundtrack\n"
                  << "  Q / E, M      : Music vol - / +, Mute Music\n"
                  << "  Z / C, N      : SFX vol - / +, Mute SFX\n"
                  << "  5 / 6 / 7     : Toggle Layer 1 (Base) / Layer 2 (Perc) / Layer 3 (Synth)\n"
                  << "  8             : Cycle selected layer for volume tuning\n"
                  << "  B / G         : Selected layer vol - / +\n"
                  << "  F             : Start code-driven fade on active soundtrack\n"
                  << "  K             : Start code-driven crossfade between Level1 & Level2\n"
                  << "  F4 / F5 / F6  : Context -> Exploration / Combat / SafeZone\n"
                  << "  R / X         : Reset volumes & unmute / Stop all audio\n"
                  << "==============================================\n\n";
    }

    void AudioDemoController::adjustCategoryVolume(engine::AudioCategory category, float delta)
    {
        const float nextVolume = clampVolume(engine::AudioFacade::getVolume(category) + delta);
        engine::AudioFacade::setVolume(category, nextVolume);
    }

    void AudioDemoController::toggleMute(engine::AudioCategory category, const char* label)
    {
        const bool nextMuted = !engine::AudioFacade::isMuted(category);
        engine::AudioFacade::setMuted(category, nextMuted);
        std::cout << "[Audio] " << label << " muted=" << (nextMuted ? "true" : "false") << '\n';
    }

    void AudioDemoController::toggleMusicSource(engine::AudioSource& source, const char* label)
    {
        if (source.isPlaying())
        {
            source.stop();
            std::cout << "[Music] Stopped " << label << '\n';
        }
        else
        {
            source.play(true);
            std::cout << "[Music] Playing " << label << '\n';
        }
    }

    void AudioDemoController::startFade(engine::AudioSource& source,
                                          float startVol,
                                          float endVol,
                                          float durationSec,
                                          bool stopAtEnd,
                                          bool startPlaybackIfNeeded)
    {
        const float clampedStart = clampVolume(startVol);
        const float clampedEnd = clampVolume(endVol);

        source.setVolume(clampedStart);
        if (startPlaybackIfNeeded && !source.isPlaying())
        {
            source.play(true);
        }

        if (durationSec <= 0.0F)
        {
            source.setVolume(clampedEnd);
            if (stopAtEnd)
            {
                source.stop();
            }
            return;
        }

        for (auto& job : fades_)
        {
            if (!job.active || job.source == &source)
            {
                job = FadeJob{&source, clampedStart, clampedEnd, 0.0F, durationSec, stopAtEnd, true};
                return;
            }
        }
    }

    void AudioDemoController::updateFades(float dt)
    {
        bool anyUpdated = false;
        for (auto& job : fades_)
        {
            if (!job.active || job.source == nullptr)
            {
                continue;
            }

            job.elapsed += dt;
            const float t = std::clamp(job.elapsed / job.duration, 0.0F, 1.0F);
            const float vol = job.startVolume + ((job.endVolume - job.startVolume) * t);
            job.source->setVolume(vol);

            if (t >= 1.0F)
            {
                job.active = false;
                if (job.stopWhenFinished)
                {
                    job.source->stop();
                }
                anyUpdated = true;
            }
        }

        if (anyUpdated)
        {
            std::cout << "[Fade] Completed transition\n";
            printAudioStatus();
        }
    }

    void AudioDemoController::triggerActiveTrackFade()
    {
        engine::AudioSource& activeTrack = activeLevelIsOne_ ? level1Music_ : level2Music_;
        const bool fadingOut = activeTrack.isPlaying() && activeTrack.getVolume() > 0.15F;
        if (fadingOut)
        {
            std::cout << "[Fade] Fading OUT active soundtrack (" << DEFAULT_FADE_DURATION_SEC << "s)\n";
            startFade(activeTrack, activeTrack.getVolume(), 0.0F, DEFAULT_FADE_DURATION_SEC, true, false);
        }
        else
        {
            std::cout << "[Fade] Fading IN active soundtrack (" << DEFAULT_FADE_DURATION_SEC << "s)\n";
            startFade(activeTrack, 0.0F, 1.0F, DEFAULT_FADE_DURATION_SEC, false, true);
        }
    }

    void AudioDemoController::triggerLevelCrossfade()
    {
        const bool targetIsLevelOne = !activeLevelIsOne_;
        engine::AudioSource& outgoing = activeLevelIsOne_ ? level1Music_ : level2Music_;
        engine::AudioSource& incoming = targetIsLevelOne ? level1Music_ : level2Music_;

        if (level1Audio_.contextMusic != nullptr)
        {
            level1Audio_.contextMusic->stop();
        }
        if (level2Audio_.contextMusic != nullptr)
        {
            level2Audio_.contextMusic->stop();
        }

        activeLevelIsOne_ = targetIsLevelOne;
        scene_.activateLevel(activeLevelIsOne_ ? level1_ : level2_);

        auto& nextSet = activeLevelAudio();
        if (nextSet.sfxSlash != nullptr)
        {
            nextSet.sfxSlash->stop();
        }
        if (nextSet.sfxCoin != nullptr)
        {
            nextSet.sfxCoin->stop();
        }

        std::cout << "[Crossfade] Switching to " << (activeLevelIsOne_ ? "Level1" : "Level2") << " over "
                  << DEFAULT_FADE_DURATION_SEC << "s\n";

        startFade(
            outgoing, outgoing.isPlaying() ? outgoing.getVolume() : 0.8F, 0.0F, DEFAULT_FADE_DURATION_SEC, true, false);
        startFade(incoming, 0.0F, 1.0F, DEFAULT_FADE_DURATION_SEC, false, true);
    }

    void AudioDemoController::setLayerState(std::size_t index, bool layerEnabled, float targetVol, bool smoothFade)
    {
        if (index >= layers_.size())
        {
            return;
        }
        auto& layer = layers_[index];
        auto& src = layerSource(index);
        layer.enabled = layerEnabled;
        layer.targetVolume = clampVolume(targetVol);

        if (layer.enabled)
        {
            const float desired = layer.targetVolume;
            layer.currentVolume = desired;
            if (smoothFade)
            {
                startFade(src, 0.0F, desired, 0.6F, false, true);
            }
            else
            {
                src.setVolume(desired);
                src.play(true);
            }
        }
        else
        {
            layer.currentVolume = 0.0F;
            if (smoothFade && src.isPlaying())
            {
                startFade(src, src.getVolume(), 0.0F, 0.5F, true, false);
            }
            else
            {
                src.setVolume(0.0F);
                src.stop();
            }
        }
    }

    void AudioDemoController::toggleLayer(std::size_t index)
    {
        if (index >= layers_.size())
        {
            return;
        }
        const bool nextEnabled = !layers_[index].enabled;
        const float vol = nextEnabled ? std::max(layers_[index].targetVolume, 0.5F) : 0.0F;
        setLayerState(index, nextEnabled, vol, true);
        std::cout << "[Layers] " << layers_[index].name << " -> " << (nextEnabled ? "ON" : "OFF") << '\n';
    }

    void AudioDemoController::adjustSelectedLayerVolume(float delta)
    {
        auto& layer = layers_[selectedLayerIndex_];
        auto& src = layerSource(selectedLayerIndex_);
        layer.targetVolume = clampVolume(layer.targetVolume + delta);
        if (layer.enabled)
        {
            layer.currentVolume = layer.targetVolume;
            src.setVolume(layer.targetVolume);
        }
        std::cout << "[Layers] " << layer.name << " targetVolume=" << std::fixed << std::setprecision(2)
                  << layer.targetVolume << '\n';
    }

    void AudioDemoController::applyContextMusic(GameContext nextContext, bool logChange)
    {
        context_ = nextContext;
        if (logChange)
        {
            std::cout << "[Context] Switched to " << contextToString(context_) << '\n';
        }

        // Stop level soundtracks and any active fades on them when entering a context
        for (auto& job : fades_)
        {
            if (job.source == &level1Music_ || job.source == &level2Music_)
            {
                job.active = false;
            }
        }
        level1Music_.stop();
        level2Music_.stop();

        // Keep manual layers off so only the context track plays
        for (std::size_t i = 0; i < layers_.size(); ++i)
        {
            setLayerState(i, false, 0.0F, false);
        }

        const char* contextAsset = CONTEXT_EXPLORATION_MUSIC_ASSET;
        switch (context_)
        {
            case GameContext::Exploration:
                contextAsset = CONTEXT_EXPLORATION_MUSIC_ASSET;
                break;
            case GameContext::Combat:
                contextAsset = CONTEXT_COMBAT_MUSIC_ASSET;
                break;
            case GameContext::SafeZone:
                contextAsset = CONTEXT_SAFEZONE_MUSIC_ASSET;
                break;
        }

        auto& audioSet = activeLevelAudio();
        if (audioSet.contextMusic != nullptr)
        {
            audioSet.contextMusic->stop();
            audioSet.contextMusic->setAudioClip(resolveClipHandle(contextAsset));
            audioSet.contextMusic->setVolume(0.85F);
            audioSet.contextMusic->play(true);
        }
    }

    void AudioDemoController::activateLevelSoundtrack(bool toLevelOne)
    {
        for (auto& job : fades_)
        {
            if (job.source == &level1Music_ || job.source == &level2Music_)
            {
                job.active = false;
            }
        }

        level1Music_.stop();
        level2Music_.stop();
        if (level1Audio_.contextMusic != nullptr)
        {
            level1Audio_.contextMusic->stop();
        }
        if (level2Audio_.contextMusic != nullptr)
        {
            level2Audio_.contextMusic->stop();
        }
        if (level1Audio_.sfxSlash != nullptr)
        {
            level1Audio_.sfxSlash->stop();
        }
        if (level1Audio_.sfxCoin != nullptr)
        {
            level1Audio_.sfxCoin->stop();
        }
        if (level2Audio_.sfxSlash != nullptr)
        {
            level2Audio_.sfxSlash->stop();
        }
        if (level2Audio_.sfxCoin != nullptr)
        {
            level2Audio_.sfxCoin->stop();
        }

        activeLevelIsOne_ = toLevelOne;
        scene_.activateLevel(activeLevelIsOne_ ? level1_ : level2_);

        if (activeLevelIsOne_)
        {
            level1Music_.setVolume(1.0F);
            level1Music_.play(true);
        }
        else
        {
            level2Music_.setVolume(1.0F);
            level2Music_.play(true);
        }
    }

    void AudioDemoController::switchLevel(bool toLevelOne)
    {
        if (toLevelOne == activeLevelIsOne_)
        {
            return;
        }
        std::cout << "[Level] Switching to " << (toLevelOne ? "Level1" : "Level2") << '\n';
        activateLevelSoundtrack(toLevelOne);
        printAudioStatus();
    }

    void AudioDemoController::stopAllDemoAudio()
    {
        for (auto& job : fades_)
        {
            job.active = false;
        }
        for (std::size_t i = 0; i < layers_.size(); ++i)
        {
            layers_[i].enabled = false;
            layers_[i].currentVolume = 0.0F;
            layerSource(i).stop();
        }
        level1Music_.stop();
        level2Music_.stop();
        if (level1Audio_.extraMusic != nullptr)
        {
            level1Audio_.extraMusic->stop();
        }
        if (level2Audio_.extraMusic != nullptr)
        {
            level2Audio_.extraMusic->stop();
        }
        if (level1Audio_.contextMusic != nullptr)
        {
            level1Audio_.contextMusic->stop();
        }
        if (level2Audio_.contextMusic != nullptr)
        {
            level2Audio_.contextMusic->stop();
        }
        if (level1Audio_.sfxSlash != nullptr)
        {
            level1Audio_.sfxSlash->stop();
        }
        if (level1Audio_.sfxCoin != nullptr)
        {
            level1Audio_.sfxCoin->stop();
        }
        if (level2Audio_.sfxSlash != nullptr)
        {
            level2Audio_.sfxSlash->stop();
        }
        if (level2Audio_.sfxCoin != nullptr)
        {
            level2Audio_.sfxCoin->stop();
        }
        engine::AudioFacade::stopAll();
    }

    void AudioDemoController::printAudioStatus() const
    {
        const auto& audioSet = activeLevelAudio();
        const bool extraPlaying = (audioSet.extraMusic != nullptr) && audioSet.extraMusic->isPlaying();
        const bool contextPlaying = (audioSet.contextMusic != nullptr) && audioSet.contextMusic->isPlaying();
        std::cout << std::fixed << std::setprecision(2)
                  << "[Status] Context=" << contextToString(context_)
                  << (contextPlaying ? " (playing)" : "")
                  << " | Level=" << (activeLevelIsOne_ ? "Level1" : "Level2")
                  << " | MusicVol=" << engine::AudioFacade::getVolume(engine::AudioCategory::Music)
                  << (engine::AudioFacade::isMuted(engine::AudioCategory::Music) ? " (M)" : "")
                  << " | SfxVol=" << engine::AudioFacade::getVolume(engine::AudioCategory::Sfx)
                  << (engine::AudioFacade::isMuted(engine::AudioCategory::Sfx) ? " (M)" : "")
                  << " | L1=" << (level1Music_.isPlaying() ? level1Music_.getVolume() : 0.0F)
                  << " | L2=" << (level2Music_.isPlaying() ? level2Music_.getVolume() : 0.0F)
                  << " | Extra=" << (extraPlaying ? "on" : "off")
                  << " | SelLayer=" << layers_[selectedLayerIndex_].name
                  << " | Layers=[";
        for (std::size_t i = 0; i < layers_.size(); ++i)
        {
            if (i > 0)
            {
                std::cout << ", ";
            }
            std::cout << layers_[i].name << ":" << (layers_[i].enabled ? "ON" : "OFF")
                      << "(" << layers_[i].targetVolume << ")";
        }
        std::cout << "]\n";
    }
} // namespace demo