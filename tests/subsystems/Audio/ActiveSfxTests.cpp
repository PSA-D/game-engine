#include <catch2/catch_test_macros.hpp>

#include "subsystems/audio/ActiveSfx.h"

using engine::subsystems::ActiveSfx;

TEST_CASE("ActiveSfx has sensible defaults")
{
    const ActiveSfx sfx;

    REQUIRE_FALSE(sfx.voice.isValid());

    REQUIRE(sfx.volume == 1.0F);
    REQUIRE(sfx.remaining == 0.0F);
}
