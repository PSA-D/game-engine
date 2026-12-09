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
                                           engine::AudioSource& extraMusicRef,
                                           engine::AudioSource& layerBaseRef,
                                           engine::AudioSource& layerPercRef,
                                           engine::AudioSource& layerSynthRef,
                                           engine::AudioSource& sfxSlashRef,
                                           engine::AudioSource& sfxCoinRef)
        : BehaviourScript(owner)
        , scene_(sceneRef)
        , level1_(level1Ref)
        , level2_(level2Ref)
        , level1Music_(level1MusicRef)
        , level2Music_(level2MusicRef)
        , extraMusic_(extraMusicRef)
        , layers_{{
              MusicLayerState{layerBaseRef, "Layer1-Base", false, 0.8F, 0.0F},
              MusicLayerState{layerPercRef, "Layer2-Perc", false, 0.7F, 0.0F},
              MusicLayerState{layerSynthRef, "Layer3-Synth", false, 0.7F, 0.0F},
          }}
        , sfxSlash_(sfxSlashRef)
        , sfxCoin_(sfxCoinRef)
        , lastFrameTime_(std::chrono::steady_clock::now())
    {
        printControls();
        activateLevelSoundtrack(true);
        applyContextMusic(GameContext::Exploration, false);
        printAudioStatus();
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
        switch (key)
        {
            case engine::KeyCode::Space:
                std::cout << "Jump started\n";
                sfxSlash_.play(false);
                break;

            // Task 1: SFX & music channels
            case engine::KeyCode::Num1:
                std::cout << "[SFX] Channel 1 -> " << SFX_SLASH_ASSET << '\n';
                sfxSlash_.play(false);
                break;
            case engine::KeyCode::Num2:
                std::cout << "[SFX] Channel 2 -> " << SFX_COIN_ASSET << '\n';
                sfxCoin_.play(false);
                break;
            case engine::KeyCode::Num3:
                toggleMusicSource(extraMusic_, "ExtraMusic (sample3.ogg)");
                printAudioStatus();
                break;
            case engine::KeyCode::Num4:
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

            // Task 2: Game context switching
            case engine::KeyCode::F3:
                applyContextMusic(GameContext::Exploration, true);
                printAudioStatus();
                break;
            case engine::KeyCode::F4:
                applyContextMusic(GameContext::Combat, true);
                printAudioStatus();
                break;
            case engine::KeyCode::F5:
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
                  << "  F3 / F4 / F5  : Context -> Exploration / Combat / SafeZone\n"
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

        activeLevelIsOne_ = targetIsLevelOne;
        scene_.activateLevel(activeLevelIsOne_ ? level1_ : level2_);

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
        layer.enabled = layerEnabled;
        layer.targetVolume = clampVolume(targetVol);

        if (layer.enabled)
        {
            const float desired = layer.targetVolume;
            layer.currentVolume = desired;
            if (smoothFade)
            {
                startFade(layer.source, 0.0F, desired, 0.6F, false, true);
            }
            else
            {
                layer.source.setVolume(desired);
                layer.source.play(true);
            }
        }
        else
        {
            layer.currentVolume = 0.0F;
            if (smoothFade && layer.source.isPlaying())
            {
                startFade(layer.source, layer.source.getVolume(), 0.0F, 0.5F, true, false);
            }
            else
            {
                layer.source.setVolume(0.0F);
                layer.source.stop();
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
        layer.targetVolume = clampVolume(layer.targetVolume + delta);
        if (layer.enabled)
        {
            layer.currentVolume = layer.targetVolume;
            layer.source.setVolume(layer.targetVolume);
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

        switch (context_)
        {
            case GameContext::Exploration:
                setLayerState(0, true, 0.8F, logChange);
                setLayerState(1, false, 0.0F, logChange);
                setLayerState(2, false, 0.0F, logChange);
                break;
            case GameContext::Combat:
                setLayerState(0, true, 1.0F, logChange);
                setLayerState(1, true, 0.9F, logChange);
                setLayerState(2, true, 0.75F, logChange);
                break;
            case GameContext::SafeZone:
                setLayerState(0, false, 0.0F, logChange);
                setLayerState(1, false, 0.0F, logChange);
                setLayerState(2, true, 0.5F, logChange);
                break;
        }
    }

    void AudioDemoController::activateLevelSoundtrack(bool toLevelOne)
    {
        activeLevelIsOne_ = toLevelOne;
        if (activeLevelIsOne_)
        {
            scene_.activateLevel(level1_);
            level2Music_.stop();
            level1Music_.setVolume(1.0F);
            level1Music_.play(true);
        }
        else
        {
            scene_.activateLevel(level2_);
            level1Music_.stop();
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
        for (auto& layer : layers_)
        {
            layer.enabled = false;
            layer.currentVolume = 0.0F;
            layer.source.stop();
        }
        level1Music_.stop();
        level2Music_.stop();
        extraMusic_.stop();
        sfxSlash_.stop();
        sfxCoin_.stop();
        engine::AudioFacade::stopAll();
    }

    void AudioDemoController::printAudioStatus() const
    {
        std::cout << std::fixed << std::setprecision(2)
                  << "[Status] Context=" << contextToString(context_)
                  << " | Level=" << (activeLevelIsOne_ ? "Level1" : "Level2")
                  << " | MusicVol=" << engine::AudioFacade::getVolume(engine::AudioCategory::Music)
                  << (engine::AudioFacade::isMuted(engine::AudioCategory::Music) ? " (M)" : "")
                  << " | SfxVol=" << engine::AudioFacade::getVolume(engine::AudioCategory::Sfx)
                  << (engine::AudioFacade::isMuted(engine::AudioCategory::Sfx) ? " (M)" : "")
                  << " | L1=" << (level1Music_.isPlaying() ? level1Music_.getVolume() : 0.0F)
                  << " | L2=" << (level2Music_.isPlaying() ? level2Music_.getVolume() : 0.0F)
                  << " | Extra=" << (extraMusic_.isPlaying() ? "on" : "off")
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