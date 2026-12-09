#include "AudioDemoController.h"
#include "DemoAudioConfig.h"
#include "core/Engine.h"
#include "core/EngineConfig.h"
#include "facades/AudioFacade.h"
#include "facades/InputFacade.h"
#include "facades/PersistenceFacade.h"
#include "runtime/AudioCategory.h"
#include "runtime/AudioSource.h"
#include "runtime/GameObject.h"
#include "runtime/Level.h"
#include "runtime/Region.h"
#include "runtime/SceneManager.h"

// TODO: Voeg hier de header van de publieke Assets-facade toe zodra deze klaar is.

#include <cstdlib>
#include <exception>
#include <iostream>

auto main() -> int
{
    try
    {
        engine::EngineConfig config;
        config.appName = "Dungeon Crawler";
        config.windowSize = demo::WINDOW_SIZE;

        engine::Engine game{config};

        // Demo persistence: award 100 gold every launch.
        auto save = engine::PersistenceFacade::loadGame(demo::SAVE_SLOT).value_or(engine::DataNode::makeObject());
        const auto gold = save.get("gold") ? save.get("gold")->tryInt().value_or(0) : 0;
        save.set("gold", engine::DataNode(gold + 100));
        engine::PersistenceFacade::saveGame(demo::SAVE_SLOT, save);
        std::cout << "Player has " << gold + 100 << " gold.\n";

        engine::Scene& scene = game.getSceneManager().createScene("MainScene");
        engine::Level& level1 = scene.createLevel("Level1");
        engine::Level& level2 = scene.createLevel("Level2");

        engine::Region& region1 = level1.createRegion("Main1");
        engine::Region& region2 = level2.createRegion("Main2");
        level1.activateRegion(region1);
        level2.activateRegion(region2);
        scene.activateLevel(level1);

        // TODO: Vervang alle demo::resolveClipHandle(...)-aanroepen hieronder door de
        // LoadAudioClip-methode van de Assets-facade zodra deze beschikbaar is.
        auto& l1MusicObj = region1.createGameObject("Level1Soundtrack");
        auto& l1Music = l1MusicObj.addComponent<engine::AudioSource>();
        l1Music.setAudioClip(demo::resolveClipHandle(demo::LEVEL1_MUSIC_ASSET));
        l1Music.setCategory(engine::AudioCategory::Music);
        l1Music.setLooping(true);
        l1Music.setVolume(1.0F);

        auto& l2MusicObj = region2.createGameObject("Level2Soundtrack");
        auto& l2Music = l2MusicObj.addComponent<engine::AudioSource>();
        l2Music.setAudioClip(demo::resolveClipHandle(demo::LEVEL2_MUSIC_ASSET));
        l2Music.setCategory(engine::AudioCategory::Music);
        l2Music.setLooping(true);
        l2Music.setVolume(1.0F);

        auto& extraMusicObj = region1.createGameObject("ExtraMusicChannel");
        auto& extraMusic = extraMusicObj.addComponent<engine::AudioSource>();
        extraMusic.setAudioClip(demo::resolveClipHandle(demo::EXTRA_MUSIC_ASSET));
        extraMusic.setCategory(engine::AudioCategory::Music);
        extraMusic.setLooping(true);
        extraMusic.setVolume(0.8F);

        auto& layerBaseObj = region1.createGameObject("MusicLayerBase");
        auto& layerBase = layerBaseObj.addComponent<engine::AudioSource>();
        layerBase.setAudioClip(demo::resolveClipHandle(demo::LAYER_BASE_ASSET));
        layerBase.setCategory(engine::AudioCategory::Music);
        layerBase.setLooping(true);
        layerBase.setVolume(0.8F);

        auto& layerPercObj = region1.createGameObject("MusicLayerPerc");
        auto& layerPerc = layerPercObj.addComponent<engine::AudioSource>();
        layerPerc.setAudioClip(demo::resolveClipHandle(demo::LAYER_PERC_ASSET));
        layerPerc.setCategory(engine::AudioCategory::Music);
        layerPerc.setLooping(true);
        layerPerc.setVolume(0.7F);

        auto& layerSynthObj = region1.createGameObject("MusicLayerSynth");
        auto& layerSynth = layerSynthObj.addComponent<engine::AudioSource>();
        layerSynth.setAudioClip(demo::resolveClipHandle(demo::LAYER_SYNTH_ASSET));
        layerSynth.setCategory(engine::AudioCategory::Music);
        layerSynth.setLooping(true);
        layerSynth.setVolume(0.7F);

        auto& sfxSlashObj = region1.createGameObject("SfxSlashChannel");
        auto& sfxSlash = sfxSlashObj.addComponent<engine::AudioSource>();
        sfxSlash.setAudioClip(demo::resolveClipHandle(demo::SFX_SLASH_ASSET));
        sfxSlash.setCategory(engine::AudioCategory::Sfx);
        sfxSlash.setLooping(false);
        sfxSlash.setVolume(1.0F);

        auto& sfxCoinObj = region1.createGameObject("SfxCoinChannel");
        auto& sfxCoin = sfxCoinObj.addComponent<engine::AudioSource>();
        sfxCoin.setAudioClip(demo::resolveClipHandle(demo::SFX_COIN_ASSET));
        sfxCoin.setCategory(engine::AudioCategory::Sfx);
        sfxCoin.setLooping(false);
        sfxCoin.setVolume(1.0F);

        engine::AudioFacade::setVolume(engine::AudioCategory::Music, demo::DEFAULT_MUSIC_VOLUME);
        engine::AudioFacade::setVolume(engine::AudioCategory::Sfx, demo::DEFAULT_SFX_VOLUME);

        engine::GameObject& player = region1.createGameObject("Player");
        auto& controller = player.addComponent<demo::AudioDemoController>(
            scene, level1, level2, l1Music, l2Music, extraMusic, layerBase, layerPerc, layerSynth, sfxSlash, sfxCoin);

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