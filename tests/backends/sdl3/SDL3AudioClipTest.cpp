#include <catch2/catch_test_macros.hpp>

#include "backends/sdl3/SDL3MixerAudio.h"
#include "platform/AudioData.h"

#include <vector>

using engine::backends::SDL3MixerAudio;
using engine::platform::AudioData;

namespace
{
    auto createValidAudioData() -> AudioData
    {
        AudioData data;
        data.sampleRate = 44100;
        data.channels = 1;

        // One second of silence.
        data.samples.resize(44100, 0);

        return data;
    }
}

TEST_CASE("SDL3MixerAudio can be constructed")
{
    REQUIRE_NOTHROW(SDL3MixerAudio{});
}

TEST_CASE("SDL3MixerAudio creates clip from valid audio data",
          "[backend][audio][integration]")
{
    SDL3MixerAudio backend;

    AudioData data = createValidAudioData();

    auto clip = backend.createClip(data);

    REQUIRE(clip != nullptr);
}

TEST_CASE("SDL3MixerAudio rejects zero sample rate",
          "[backend][audio][integration]")
{
    SDL3MixerAudio backend;

    AudioData data = createValidAudioData();
    data.sampleRate = 0;

    auto clip = backend.createClip(data);

    REQUIRE(clip == nullptr);
}

TEST_CASE("SDL3MixerAudio rejects zero channels",
          "[backend][audio][integration]")
{
    SDL3MixerAudio backend;

    AudioData data = createValidAudioData();
    data.channels = 0;

    auto clip = backend.createClip(data);

    REQUIRE(clip == nullptr);
}

TEST_CASE("SDL3MixerAudio rejects too many channels",
          "[backend][audio][integration]")
{
    SDL3MixerAudio backend;

    AudioData data = createValidAudioData();
    data.channels = 9;

    auto clip = backend.createClip(data);

    REQUIRE(clip == nullptr);
}

TEST_CASE("SDL3MixerAudio rejects empty sample buffer",
          "[backend][audio][integration]")
{
    SDL3MixerAudio backend;

    AudioData data = createValidAudioData();
    data.samples.clear();

    auto clip = backend.createClip(data);

    REQUIRE(clip == nullptr);
}

TEST_CASE("SDL3MixerAudio rejects sample count not divisible by channels",
          "[backend][audio][integration]")
{
    SDL3MixerAudio backend;

    AudioData data;
    data.sampleRate = 44100;
    data.channels = 2;
    data.samples = {1, 2, 3};

    auto clip = backend.createClip(data);

    REQUIRE(clip == nullptr);
}

TEST_CASE("SDL3MixerAudio can play valid clip",
          "[backend][audio][integration]")
{
    SDL3MixerAudio backend;

    AudioData data = createValidAudioData();

    auto clip = backend.createClip(data);

    REQUIRE(clip != nullptr);

    const auto handle = backend.play(*clip, 1.0F, 1.0F, false);

    REQUIRE(handle.isValid());
}

TEST_CASE("SDL3MixerAudio accepts stop on active voice",
          "[backend][audio][integration]")
{
    SDL3MixerAudio backend;

    AudioData data = createValidAudioData();

    auto clip = backend.createClip(data);

    REQUIRE(clip != nullptr);

    const auto handle = backend.play(*clip, 1.0F, 1.0F, false);

    REQUIRE(handle.isValid());

    backend.stop(handle);

    SUCCEED();
}

TEST_CASE("SDL3MixerAudio accepts pause and resume on active voice",
          "[backend][audio][integration]")
{
    SDL3MixerAudio backend;

    AudioData data = createValidAudioData();

    auto clip = backend.createClip(data);

    REQUIRE(clip != nullptr);

    const auto handle = backend.play(*clip, 1.0F, 1.0F, false);

    REQUIRE(handle.isValid());

    backend.pause(handle);
    backend.resume(handle);

    SUCCEED();
}

TEST_CASE("SDL3MixerAudio accepts master volume changes",
          "[backend][audio][integration]")
{
    SDL3MixerAudio backend;

    backend.setMasterVolume(0.0F);
    backend.setMasterVolume(0.5F);
    backend.setMasterVolume(1.0F);

    SUCCEED();
}