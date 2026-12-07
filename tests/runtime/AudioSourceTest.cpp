#include "runtime/AudioSource.h"

#include "runtime/AudioCategory.h"
#include "runtime/EventBus.h"
#include "runtime/GameObject.h"
#include "runtime/Level.h"
#include "runtime/PlaybackState.h"
#include "runtime/Region.h"
#include "runtime/Scene.h"
#include "runtime/SceneManager.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

namespace engine
{
    namespace
    {
        struct TestSceneContext
        {
            EventBus eventBus;
            SceneManager sceneManager{eventBus};
            Scene& scene;
            Level& level;
            Region& region;
            GameObject& gameObject;

            TestSceneContext()
                : scene{sceneManager.createScene("AudioTestScene")}
                , level{scene.createLevel("MainLevel")}
                , region{level.createRegion("MainRegion")}
                , gameObject{[&]() -> GameObject&
                             {
                                 scene.activateLevel(level);
                                 level.activateRegion(region);
                                 return scene.createGameObject("AudioObject");
                             }()}
            {
            }
        };
    } // namespace

    TEST_CASE("AudioSource heeft verwachte standaardwaarden", "[unit][audio]")
    {
        TestSceneContext ctx;
        AudioSource& source = ctx.gameObject.addComponent<AudioSource>();

        REQUIRE_FALSE(source.getAudioClip().isValid());
        REQUIRE_THAT(source.getVolume(), Catch::Matchers::WithinAbs(1.0F, 1e-5F));
        REQUIRE_FALSE(source.isLooping());
        REQUIRE_FALSE(source.isSpatial());
        REQUIRE_FALSE(source.isPlayOnAwake());
        REQUIRE(source.getCategory() == AudioCategory::Sfx);
        REQUIRE(source.getPlaybackState() == PlaybackState::Stopped);
        REQUIRE(source.isStopped());
        REQUIRE_FALSE(source.isPlaying());
        REQUIRE_FALSE(source.isPaused());
    }

    TEST_CASE("AudioSource setters en volume clamping werken correct", "[unit][audio]")
    {
        TestSceneContext ctx;
        AudioSource& source = ctx.gameObject.addComponent<AudioSource>();

        source.setVolume(2.5F);
        REQUIRE_THAT(source.getVolume(), Catch::Matchers::WithinAbs(1.0F, 1e-5F));

        source.setVolume(-0.75F);
        REQUIRE_THAT(source.getVolume(), Catch::Matchers::WithinAbs(0.0F, 1e-5F));

        source.setVolume(0.45F);
        REQUIRE_THAT(source.getVolume(), Catch::Matchers::WithinAbs(0.45F, 1e-5F));

        source.setLooping(true);
        REQUIRE(source.isLooping());

        source.setSpatial(true);
        REQUIRE(source.isSpatial());

        source.setPlayOnAwake(true);
        REQUIRE(source.isPlayOnAwake());

        source.setCategory(AudioCategory::Music);
        REQUIRE(source.getCategory() == AudioCategory::Music);
    }

    TEST_CASE("AudioSource playback state transitions verlopen volgens verwachting", "[unit][audio]")
    {
        TestSceneContext ctx;
        AudioSource& source = ctx.gameObject.addComponent<AudioSource>();

        // pause() vanuit Stopped blijft Stopped
        source.pause();
        REQUIRE(source.isStopped());

        source.play(true);
        REQUIRE(source.isPlaying());
        REQUIRE(source.isLooping());

        source.pause();
        REQUIRE(source.isPaused());
        REQUIRE_FALSE(source.isPlaying());

        source.stop();
        REQUIRE(source.isStopped());
        REQUIRE_FALSE(source.isPaused());
    }
} // namespace engine
