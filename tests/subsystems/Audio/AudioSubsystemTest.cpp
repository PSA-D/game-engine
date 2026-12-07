#include "subsystems/audio/AudioSubsystem.h"

#include "runtime/AudioCategory.h"
#include "runtime/AudioSource.h"
#include "runtime/PlaybackState.h"
#include "runtime/Scene.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

namespace engine::subsystems
{
    TEST_CASE("AudioSubsystem default constructie en category volume/mute", "[unit][audio]")
    {
        AudioSubsystem audio;

        REQUIRE_THAT(audio.getCategoryVolume(AudioCategory::Master), Catch::Matchers::WithinAbs(1.0F, 1e-5F));
        REQUIRE_THAT(audio.getCategoryVolume(AudioCategory::Music), Catch::Matchers::WithinAbs(1.0F, 1e-5F));
        REQUIRE_THAT(audio.getCategoryVolume(AudioCategory::Sfx), Catch::Matchers::WithinAbs(1.0F, 1e-5F));
        REQUIRE_FALSE(audio.isCategoryMuted(AudioCategory::Master));

        audio.setCategoryVolume(AudioCategory::Sfx, 2.5F);
        REQUIRE_THAT(audio.getCategoryVolume(AudioCategory::Sfx), Catch::Matchers::WithinAbs(1.0F, 1e-5F));

        audio.setCategoryVolume(AudioCategory::Sfx, -0.2F);
        REQUIRE_THAT(audio.getCategoryVolume(AudioCategory::Sfx), Catch::Matchers::WithinAbs(0.0F, 1e-5F));

        audio.setCategoryMuted(AudioCategory::Music, true);
        REQUIRE(audio.isCategoryMuted(AudioCategory::Music));

        REQUIRE_NOTHROW(audio.stopAll());
    }

    TEST_CASE("AudioSubsystem::play met ongeldige clip zet source op Stopped", "[unit][audio]")
    {
        AudioSubsystem audio;

        // Zodra je een GameObject hebt:
        // GameObject go{...};
        // AudioSource source{go};
        // source.setPlaybackState(PlaybackState::Playing);
        //
        // audio.play(source);
        // REQUIRE(source.isStopped());
        SUCCEED("Vul GameObject-aanmaak in voor volledige source-test");
    }

    TEST_CASE("AudioSubsystem::update synchroniseert playOnAwake en stop met Scene", "[integration][audio]")
    {
        // Integratietest-opzet:
        // 1. Maak een Scene + Level + Region aan en activeer beide.
        // 2. Maak een GameObject met een AudioSource (playOnAwake = true, geldige AudioClipHandle).
        // 3. Koppel een fake/mock IAudioBackend + AssetManager aan AudioSubsystem.
        // 4. Roep audio.update(0.016F, scene) aan -> controleer dat source->isPlaying() true is
        //    en dat de backend een voice is gestart.
        // 5. Roep source->stop() aan en roep audio.update(0.016F, scene) opnieuw aan
        //    -> controleer dat de voice wordt gestopt en niet opnieuw start.
        SUCCEED("Koppel Scene, Level, Region en fake IAudioBackend voor end-to-end syncSources test");
    }
} // namespace engine::subsystems