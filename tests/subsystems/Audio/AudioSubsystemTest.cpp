#include "subsystems/audio/AudioSubsystem.h"

#include "runtime/AudioCategory.h"
#include "runtime/AudioSource.h"
#include "runtime/EventBus.h"
#include "runtime/GameObject.h"
#include "runtime/Level.h"
#include "runtime/PlaybackState.h"
#include "runtime/Region.h"
#include "runtime/Scene.h"
#include "runtime/SceneManager.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

namespace engine::subsystems
{
    TEST_CASE("AudioSubsystem default constructie en category volumes/mutes", "[unit][audio]")
    {
        AudioSubsystem audio;

        REQUIRE_THAT(audio.getCategoryVolume(AudioCategory::Master), Catch::Matchers::WithinAbs(1.0F, 1e-5F));
        REQUIRE_THAT(audio.getCategoryVolume(AudioCategory::Music), Catch::Matchers::WithinAbs(1.0F, 1e-5F));
        REQUIRE_THAT(audio.getCategoryVolume(AudioCategory::Sfx), Catch::Matchers::WithinAbs(1.0F, 1e-5F));
        REQUIRE_FALSE(audio.isCategoryMuted(AudioCategory::Master));
        REQUIRE_FALSE(audio.isCategoryMuted(AudioCategory::Music));
        REQUIRE_FALSE(audio.isCategoryMuted(AudioCategory::Sfx));

        audio.setCategoryVolume(AudioCategory::Master, 1.5F);
        REQUIRE_THAT(audio.getCategoryVolume(AudioCategory::Master), Catch::Matchers::WithinAbs(1.0F, 1e-5F));

        audio.setCategoryVolume(AudioCategory::Sfx, -0.25F);
        REQUIRE_THAT(audio.getCategoryVolume(AudioCategory::Sfx), Catch::Matchers::WithinAbs(0.0F, 1e-5F));

        audio.setCategoryMuted(AudioCategory::Music, true);
        REQUIRE(audio.isCategoryMuted(AudioCategory::Music));

        REQUIRE_NOTHROW(audio.stopAll());
    }

    TEST_CASE("AudioSubsystem met null backend/assets en ongeldige clip crasht niet", "[unit][audio]")
    {
        EventBus eventBus;
        SceneManager sceneManager{eventBus};
        Scene& scene = sceneManager.createScene("EmptyScene");

        AudioSubsystem audio;

        REQUIRE_NOTHROW(audio.update(0.016F, scene));

        Level& level = scene.createLevel("Level1");
        Region& region = level.createRegion("Region1");
        scene.activateLevel(level);
        level.activateRegion(region);

        GameObject& go = scene.createGameObject("Emitter");
        AudioSource& source = go.addComponent<AudioSource>();
        source.setPlaybackState(PlaybackState::Playing);

        REQUIRE_NOTHROW(audio.play(source));
        REQUIRE(source.isStopped());

        REQUIRE_NOTHROW(audio.pause(source));
        REQUIRE_NOTHROW(audio.stop(source));
        REQUIRE_NOTHROW(audio.update(0.016F, scene));
        REQUIRE_NOTHROW(audio.stopAll());
    }

    TEST_CASE("AudioSubsystem::update draait op actieve scene met AudioSource componenten", "[integration][audio]")
    {
        EventBus eventBus;
        SceneManager sceneManager{eventBus};
        Scene& scene = sceneManager.createScene("ActiveScene");

        Level& level = scene.createLevel("Level1");
        Region& region = level.createRegion("Region1");
        scene.activateLevel(level);
        level.activateRegion(region);

        GameObject& go = scene.createGameObject("MusicSource");
        AudioSource& source = go.addComponent<AudioSource>();
        source.setCategory(AudioCategory::Music);
        source.setPlayOnAwake(true);

        AudioSubsystem audio;

        // Zonder geldige AudioClipHandle / AssetManager blijft source op Stopped en crasht update niet.
        REQUIRE_NOTHROW(audio.update(0.016F, scene));
        REQUIRE(source.isStopped());
    }
} // namespace engine::subsystems
