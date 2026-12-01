#include <catch2/catch_test_macros.hpp>

#include "backends/sdl3/SDL3AudioClip.h"
#include "platform/IAudioClip.h"

#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>

namespace
{
    auto createTestAudio() -> MIX_Audio*
    {
        constexpr std::int16_t samples[] = {0, 0, 0, 0};

        SDL_AudioSpec spec{};
        spec.format = SDL_AUDIO_S16;
        spec.channels = 1;
        spec.freq = 44100;

        return MIX_LoadRawAudio(
            nullptr,
            samples,
            sizeof(samples),
            &spec);
    }
}

TEST_CASE("SDL3AudioClip returns its duration", "[audio]")
{
    MIX_Audio* audio = createTestAudio();

    REQUIRE(audio != nullptr);

    engine::backends::SDL3AudioClip clip(audio, 2.5F);

    REQUIRE(clip.getDuration() == Catch::Approx(2.5F));
}

TEST_CASE("SDL3AudioClip returns stored audio pointer", "[audio]")
{
    MIX_Audio* audio = createTestAudio();

    REQUIRE(audio != nullptr);

    engine::backends::SDL3AudioClip clip(audio, 1.0F);

    REQUIRE(clip.getAudio() == audio);
}

TEST_CASE("SDL3AudioClip can be used through IAudioClip interface", "[audio]")
{
    MIX_Audio* audio = createTestAudio();

    REQUIRE(audio != nullptr);

    engine::backends::SDL3AudioClip clip(audio, 3.75F);

    const engine::platform::IAudioClip& interfaceRef = clip;

    REQUIRE(interfaceRef.getDuration() == Catch::Approx(3.75F));
}

TEST_CASE("SDL3AudioClip preserves various duration values", "[audio]")
{
    SECTION("zero duration")
    {
        MIX_Audio* audio = createTestAudio();

        REQUIRE(audio != nullptr);

        engine::backends::SDL3AudioClip clip(audio, 0.0F);

        REQUIRE(clip.getDuration() == Catch::Approx(0.0F));
    }

    SECTION("fractional duration")
    {
        MIX_Audio* audio = createTestAudio();

        REQUIRE(audio != nullptr);

        engine::backends::SDL3AudioClip clip(audio, 0.125F);

        REQUIRE(clip.getDuration() == Catch::Approx(0.125F));
    }

    SECTION("long duration")
    {
        MIX_Audio* audio = createTestAudio();

        REQUIRE(audio != nullptr);

        engine::backends::SDL3AudioClip clip(audio, 123.456F);

        REQUIRE(clip.getDuration() == Catch::Approx(123.456F));
    }
}