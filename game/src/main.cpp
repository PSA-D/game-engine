#include "core/Engine.h"
#include "core/EngineConfig.h"
#include "facades/AudioFacade.h"
#include "facades/InputFacade.h"
#include "facades/PersistenceFacade.h"
#include "runtime/AssetHandles.h"
#include "runtime/AudioCategory.h"
#include "runtime/AudioSource.h"
#include "runtime/BehaviourScript.h"
#include "runtime/GameObject.h"
#include "runtime/IKeyListener.h"
#include "runtime/Level.h"
#include "runtime/Region.h"
#include "runtime/SceneManager.h"

#include <algorithm>
#include <cstdlib>
#include <exception>
#include <iomanip>
#include <iostream>
#include <string>

namespace
{
    constexpr engine::Size windowSize{1280, 720};
    constexpr const char* SAVE_SLOT = "demo";
    constexpr float VOLUME_STEP = 0.1F;
    constexpr float DEFAULT_MUSIC_VOLUME = 0.8F;
    constexpr float DEFAULT_SFX_VOLUME = 1.0F;

    constexpr const char* LEVEL1_MUSIC_ASSET = "audio/sample1.ogg";
    constexpr const char* LEVEL2_MUSIC_ASSET = "audio/sample2.ogg";
    constexpr const char* EXTRA_MUSIC_ASSET = "audio/sample3.ogg";
    constexpr const char* SFX_SLASH_ASSET = "audio/slashsfx.ogg";
    constexpr const char* SFX_COIN_ASSET = "audio/coinsfx.ogg";

    auto clampVolume(float value) noexcept -> float
    {
        return std::clamp(value, 0.0F, 1.0F);
    }

    // Replace with your Assets facade call (e.g. Assets::LoadAudioClip(assetPath)) once available in include/.
    auto resolveClipHandle(const char* /*assetPath*/) -> engine::AudioClipHandle
    {
        return engine::AudioClipHandle{};
    }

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
                            engine::AudioSource& sfxSlashRef,
                            engine::AudioSource& sfxCoinRef)
            : BehaviourScript(owner)
            , scene_(sceneRef)
            , level1_(level1Ref)
            , level2_(level2Ref)
            , level1Music_(level1MusicRef)
            , level2Music_(level2MusicRef)
            , extraMusic_(extraMusicRef)
            , sfxSlash_(sfxSlashRef)
            , sfxCoin_(sfxCoinRef)
        {
            printControls();
            activateLevelSoundtrack(true);
            printAudioStatus();
        }

        void onUpdate() override
        {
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
        }

        void onKeyDown(engine::KeyCode key) override
        {
            switch (key)
            {
                case engine::KeyCode::Space:
                    std::cout << "Jump started\n";
                    sfxSlash_.play(false);
                    break;

                // SFX channels
                case engine::KeyCode::Num1:
                    std::cout << "[SFX] Channel 1 -> " << SFX_SLASH_ASSET << '\n';
                    sfxSlash_.play(false);
                    break;
                case engine::KeyCode::Num2:
                    std::cout << "[SFX] Channel 2 -> " << SFX_COIN_ASSET << '\n';
                    sfxCoin_.play(false);
                    break;

                // Music channels
                case engine::KeyCode::Num3:
                    toggleMusicSource(extraMusic_, "ExtraMusic (sample3.ogg)");
                    printAudioStatus();
                    break;
                case engine::KeyCode::Num4:
                    toggleMusicSource(activeLevelIsOne_ ? level1Music_ : level2Music_, "ActiveLevelMusic");
                    printAudioStatus();
                    break;

                // Level switching + soundtrack
                case engine::KeyCode::F1:
                    switchLevel(true);
                    break;
                case engine::KeyCode::F2:
                    switchLevel(false);
                    break;

                // Music volume (Q / E) and mute (M)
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

                // SFX volume (Z / C) and mute (N)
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

                // Reset volumes/mutes (R) or stop all audio (X)
                case engine::KeyCode::R:
                    engine::AudioFacade::setMuted(engine::AudioCategory::Music, false);
                    engine::AudioFacade::setMuted(engine::AudioCategory::Sfx, false);
                    engine::AudioFacade::setVolume(engine::AudioCategory::Music, DEFAULT_MUSIC_VOLUME);
                    engine::AudioFacade::setVolume(engine::AudioCategory::Sfx, DEFAULT_SFX_VOLUME);
                    std::cout << "[Audio] Reset volumes and unmuted categories\n";
                    printAudioStatus();
                    break;
                case engine::KeyCode::X:
                    engine::AudioFacade::stopAll();
                    level1Music_.stop();
                    level2Music_.stop();
                    extraMusic_.stop();
                    sfxSlash_.stop();
                    sfxCoin_.stop();
                    std::cout << "[Audio] Stopped all audio\n";
                    printAudioStatus();
                    break;

                default:
                    break;
            }
        }

        void onKeyUp(engine::KeyCode key) override
        {
            if (key == engine::KeyCode::Space)
            {
                std::cout << "Jump ended\n";
            }
        }

    private:
        static void printControls()
        {
            std::cout << "\n=== Audio Demo Controls (Channels, Volumes & Level Soundtracks) ===\n"
                      << "  F1 / F2 : Switch to Level1 (sample1.ogg) / Level2 (sample2.ogg)\n"
                      << "  1 / 2   : Play SFX 1 (slashsfx.ogg) / SFX 2 (coinsfx.ogg)\n"
                      << "  3 / 4   : Toggle extra music (sample3.ogg) / active level soundtrack\n"
                      << "  Q / E   : Music volume - / +\n"
                      << "  Z / C   : SFX volume - / +\n"
                      << "  M / N   : Toggle mute Music / SFX\n"
                      << "  R       : Reset volumes & unmute\n"
                      << "  X       : Stop all audio\n"
                      << "====================================================================\n\n";
        }

        static void adjustCategoryVolume(engine::AudioCategory category, float delta)
        {
            const float nextVolume = clampVolume(engine::AudioFacade::getVolume(category) + delta);
            engine::AudioFacade::setVolume(category, nextVolume);
        }

        static void toggleMute(engine::AudioCategory category, const std::string& label)
        {
            const bool nextMuted = !engine::AudioFacade::isMuted(category);
            engine::AudioFacade::setMuted(category, nextMuted);
            std::cout << "[Audio] " << label << " muted=" << (nextMuted ? "true" : "false") << '\n';
        }

        static void toggleMusicSource(engine::AudioSource& source, const std::string& label)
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

        void activateLevelSoundtrack(bool toLevelOne)
        {
            activeLevelIsOne_ = toLevelOne;
            if (activeLevelIsOne_)
            {
                scene_.activateLevel(level1_);
                level2Music_.stop();
                level1Music_.play(true);
            }
            else
            {
                scene_.activateLevel(level2_);
                level1Music_.stop();
                level2Music_.play(true);
            }
        }

        void switchLevel(bool toLevelOne)
        {
            if (toLevelOne == activeLevelIsOne_)
            {
                return;
            }
            std::cout << "[Level] Switching to " << (toLevelOne ? "Level1" : "Level2") << '\n';
            activateLevelSoundtrack(toLevelOne);
            printAudioStatus();
        }

        void printAudioStatus() const
        {
            std::cout << std::fixed << std::setprecision(2)
                      << "[Status] Level=" << (activeLevelIsOne_ ? "Level1" : "Level2")
                      << " | MusicVol=" << engine::AudioFacade::getVolume(engine::AudioCategory::Music)
                      << (engine::AudioFacade::isMuted(engine::AudioCategory::Music) ? " (MUTED)" : "")
                      << " | SfxVol=" << engine::AudioFacade::getVolume(engine::AudioCategory::Sfx)
                      << (engine::AudioFacade::isMuted(engine::AudioCategory::Sfx) ? " (MUTED)" : "")
                      << " | L1Music=" << (level1Music_.isPlaying() ? "playing" : "stopped")
                      << " | L2Music=" << (level2Music_.isPlaying() ? "playing" : "stopped")
                      << " | ExtraMusic=" << (extraMusic_.isPlaying() ? "playing" : "stopped")
                      << '\n';
        }

        engine::Scene& scene_;
        engine::Level& level1_;
        engine::Level& level2_;
        engine::AudioSource& level1Music_;
        engine::AudioSource& level2Music_;
        engine::AudioSource& extraMusic_;
        engine::AudioSource& sfxSlash_;
        engine::AudioSource& sfxCoin_;
        bool activeLevelIsOne_{true};
    };
} // namespace

auto main() -> int
{
    try
    {
        engine::EngineConfig config;
        config.appName = "Dungeon Crawler";
        config.windowSize = windowSize;

        engine::Engine game{config};

        // Demo persistence: award 100 gold every launch.
        auto save = engine::PersistenceFacade::loadGame(SAVE_SLOT).value_or(engine::DataNode::makeObject());
        const auto gold = save.get("gold") ? save.get("gold")->tryInt().value_or(0) : 0;
        save.set("gold", engine::DataNode(gold + 100));
        engine::PersistenceFacade::saveGame(SAVE_SLOT, save);
        std::cout << "Player has " << gold + 100 << " gold.\n";

        engine::Scene& scene = game.getSceneManager().createScene("MainScene");
        engine::Level& level1 = scene.createLevel("Level1");
        engine::Level& level2 = scene.createLevel("Level2");

        engine::Region& region1 = level1.createRegion("Main1");
        engine::Region& region2 = level2.createRegion("Main2");
        level1.activateRegion(region1);
        level2.activateRegion(region2);
        scene.activateLevel(level1);

        auto& l1MusicObj = region1.createGameObject("Level1Soundtrack");
        auto& l1Music = l1MusicObj.addComponent<engine::AudioSource>();
        l1Music.setAudioClip(resolveClipHandle(LEVEL1_MUSIC_ASSET));
        l1Music.setCategory(engine::AudioCategory::Music);
        l1Music.setLooping(true);
        l1Music.setVolume(1.0F);

        auto& l2MusicObj = region2.createGameObject("Level2Soundtrack");
        auto& l2Music = l2MusicObj.addComponent<engine::AudioSource>();
        l2Music.setAudioClip(resolveClipHandle(LEVEL2_MUSIC_ASSET));
        l2Music.setCategory(engine::AudioCategory::Music);
        l2Music.setLooping(true);
        l2Music.setVolume(1.0F);

        auto& extraMusicObj = region1.createGameObject("ExtraMusicChannel");
        auto& extraMusic = extraMusicObj.addComponent<engine::AudioSource>();
        extraMusic.setAudioClip(resolveClipHandle(EXTRA_MUSIC_ASSET));
        extraMusic.setCategory(engine::AudioCategory::Music);
        extraMusic.setLooping(true);
        extraMusic.setVolume(0.8F);

        auto& sfxSlashObj = region1.createGameObject("SfxSlashChannel");
        auto& sfxSlash = sfxSlashObj.addComponent<engine::AudioSource>();
        sfxSlash.setAudioClip(resolveClipHandle(SFX_SLASH_ASSET));
        sfxSlash.setCategory(engine::AudioCategory::Sfx);
        sfxSlash.setLooping(false);
        sfxSlash.setVolume(1.0F);

        auto& sfxCoinObj = region1.createGameObject("SfxCoinChannel");
        auto& sfxCoin = sfxCoinObj.addComponent<engine::AudioSource>();
        sfxCoin.setAudioClip(resolveClipHandle(SFX_COIN_ASSET));
        sfxCoin.setCategory(engine::AudioCategory::Sfx);
        sfxCoin.setLooping(false);
        sfxCoin.setVolume(1.0F);

        engine::AudioFacade::setVolume(engine::AudioCategory::Music, DEFAULT_MUSIC_VOLUME);
        engine::AudioFacade::setVolume(engine::AudioCategory::Sfx, DEFAULT_SFX_VOLUME);

        engine::GameObject& player = region1.createGameObject("Player");
        auto& controller = player.addComponent<AudioDemoController>(
            scene, level1, level2, l1Music, l2Music, extraMusic, sfxSlash, sfxCoin);

        game.getSceneManager().activateScene(scene);
        engine::InputFacade::addKeyListener(&controller);

        game.run();

        engine::InputFacade::removeKeyListener(&controller);
    }
    catch (const std::exception& e)
    {
        std::cerr << "Fatal: " << e.what() << '\n';
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}