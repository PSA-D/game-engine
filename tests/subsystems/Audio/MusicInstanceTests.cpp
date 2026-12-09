#include "subsystems/audio/MusicInstance.h"

#include <catch2/catch_test_macros.hpp>

using engine::subsystems::MusicInstance;

TEST_CASE("MusicInstance has sensible defaults")
{
    const MusicInstance instance;

    REQUIRE_FALSE(instance.voice.isValid());

    REQUIRE(instance.volume == 1.0F);

    REQUIRE(instance.fadeFrom == 0.0F);
    REQUIRE(instance.fadeTo == 0.0F);
    REQUIRE(instance.fadeDuration == 0.0F);
    REQUIRE(instance.fadeElapsed == 0.0F);

    REQUIRE_FALSE(instance.stopWhenFaded);
}
