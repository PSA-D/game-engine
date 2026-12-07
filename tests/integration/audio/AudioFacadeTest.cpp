#include "facades/AudioFacade.h"

#include "core/facades/AudioBinding.h"
#include "runtime/AudioCategory.h"
#include "subsystems/audio/AudioSubsystem.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <stdexcept>

namespace engine
{
    TEST_CASE("AudioFacade gooit logic_error wanneer niet gebonden", "[unit][audio][facade]")
    {
        unbindAudio();

        REQUIRE_THROWS_AS(AudioFacade::getVolume(AudioCategory::Master), std::logic_error);
        REQUIRE_THROWS_AS(AudioFacade::setVolume(AudioCategory::Sfx, 0.5F), std::logic_error);
        REQUIRE_THROWS_AS(AudioFacade::setMuted(AudioCategory::Music, true), std::logic_error);
        REQUIRE_THROWS_AS(AudioFacade::isMuted(AudioCategory::Music), std::logic_error);
        REQUIRE_THROWS_AS(AudioFacade::stopAll(), std::logic_error);
    }

    TEST_CASE("AudioFacade delegeert globale volume, mute en stopAll naar AudioSubsystem", "[unit][audio][facade]")
    {
        subsystems::AudioSubsystem subsystem;
        bindAudio(subsystem);

        AudioFacade::setVolume(AudioCategory::Master, 0.8F);
        REQUIRE_THAT(AudioFacade::getVolume(AudioCategory::Master), Catch::Matchers::WithinAbs(0.8F, 1e-5F));

        AudioFacade::setMuted(AudioCategory::Sfx, true);
        REQUIRE(AudioFacade::isMuted(AudioCategory::Sfx));

        REQUIRE_NOTHROW(AudioFacade::stopAll());

        unbindAudio();
        REQUIRE_THROWS_AS(AudioFacade::getVolume(AudioCategory::Master), std::logic_error);
    }
} // namespace engine
