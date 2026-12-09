#include "platform/IAudioBackend.h"
#include "platform/IAudioClip.h"
#include "platform/VoiceHandle.h"
#include "runtime/EventBus.h"
#include "runtime/Level.h"
#include "runtime/Scene.h"
#include "subsystems/audio/AudioSubsystem.h"
#include "subsystems/audio/MusicContext.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <memory>
#include <unordered_map>

using Catch::Approx;
using engine::EventBus;
using engine::Scene;
using engine::platform::AudioData;
using engine::platform::IAudioBackend;
using engine::platform::IAudioClip;
using engine::platform::VoiceHandle;
using engine::subsystems::AudioSubsystem;
using engine::subsystems::MusicContext;
using engine::subsystems::MusicContextChanged;
using engine::subsystems::MusicContextProfile;
using engine::subsystems::MusicLayerTarget;

namespace
{
    class FakeAudioClip final : public IAudioClip
    {
    public:
        explicit FakeAudioClip(float durationSeconds = 10.0F)
            : duration_(durationSeconds)
        {
        }

        [[nodiscard]] float getDuration() const override
        {
            return duration_;
        }

    private:
        float duration_;
    };

    class FakeAudioBackend final : public IAudioBackend
    {
    public:
        struct VoiceRecord
        {
            const IAudioClip* clip{nullptr};
            float volume{0.0F};
            float pitch{1.0F};
            bool loop{false};
            bool playing{false};
            bool paused{false};
        };

        [[nodiscard]] std::unique_ptr<IAudioClip> loadClip(const std::filesystem::path&) override
        {
            return std::make_unique<FakeAudioClip>();
        }

        [[nodiscard]] std::unique_ptr<IAudioClip> createClip(const AudioData&) override
        {
            return std::make_unique<FakeAudioClip>();
        }

        VoiceHandle play(const IAudioClip& clip, float volume, float pitch, bool loop) override
        {
            const std::uint32_t id = nextId++;
            const VoiceHandle handle{.id = id, .generation = 1};
            voices[id] = VoiceRecord{
                .clip = &clip,
                .volume = volume,
                .pitch = pitch,
                .loop = loop,
                .playing = true,
                .paused = false,
            };
            return handle;
        }

        void stop(VoiceHandle voice) override
        {
            if (auto it = voices.find(voice.id); it != voices.end())
            {
                it->second.playing = false;
                it->second.paused = false;
                it->second.volume = 0.0F;
            }
        }

        void setVoiceVolume(VoiceHandle voice, float volume) override
        {
            if (auto it = voices.find(voice.id); it != voices.end())
            {
                it->second.volume = volume;
            }
        }

        void pause(VoiceHandle voice) override
        {
            if (auto it = voices.find(voice.id); it != voices.end() && it->second.playing)
            {
                it->second.paused = true;
            }
        }

        void resume(VoiceHandle voice) override
        {
            if (auto it = voices.find(voice.id); it != voices.end() && it->second.playing)
            {
                it->second.paused = false;
            }
        }

        void setMasterVolume(float volume) override
        {
            masterVolume = volume;
        }

        [[nodiscard]] const VoiceRecord* getVoice(VoiceHandle handle) const
        {
            const auto it = voices.find(handle.id);
            return (it != voices.end()) ? &it->second : nullptr;
        }

        std::uint32_t nextId{1};
        float masterVolume{1.0F};
        std::unordered_map<std::uint32_t, VoiceRecord> voices;
    };
} // namespace

TEST_CASE("Music layers can be started, paused, resumed, adjusted, and stopped independently", "[audio][layers]")
{
    FakeAudioBackend backend;
    AudioSubsystem subsystem;
    subsystem.setBackend(&backend);
    Scene scene{1, "TestScene"};
    auto& level = scene.createLevel("TestLevel");
    scene.activateLevel(level);

    FakeAudioClip ambientClip;
    FakeAudioClip combatClip;

    const VoiceHandle ambient = subsystem.playMusicLayer("ambient", ambientClip, 0.8F, true, 0.0F);
    const VoiceHandle combat = subsystem.playMusicLayer("combat", combatClip, 0.6F, true, 0.0F);

    REQUIRE(ambient.isValid());
    REQUIRE(combat.isValid());
    CHECK(backend.getVoice(ambient)->volume == Approx(0.8F));
    CHECK(backend.getVoice(combat)->volume == Approx(0.6F));

    subsystem.pauseMusicLayer("combat", 0.0F);
    CHECK(backend.getVoice(combat)->paused == true);
    CHECK(backend.getVoice(ambient)->paused == false);

    subsystem.setMusicLayerVolume("ambient", 0.4F, 0.0F);
    CHECK(backend.getVoice(ambient)->volume == Approx(0.4F));
    CHECK(backend.getVoice(combat)->volume == Approx(0.6F));

    subsystem.resumeMusicLayer("combat", 0.0F);
    CHECK(backend.getVoice(combat)->paused == false);

    subsystem.stopMusicLayer("ambient", 0.0F);
    CHECK(backend.getVoice(ambient)->playing == false);
    CHECK(backend.getVoice(combat)->playing == true);

    subsystem.update(0.016F, scene);
    CHECK(backend.getVoice(combat)->playing == true);
}

TEST_CASE("Fade-in, fade-out, and crossfade advance over deltaTime using fake backend", "[audio][fades]")
{
    FakeAudioBackend backend;
    AudioSubsystem subsystem;
    subsystem.setBackend(&backend);
    Scene scene{1, "TestScene"};
    auto& level = scene.createLevel("TestLevel");
    scene.activateLevel(level);

    FakeAudioClip trackA;
    FakeAudioClip trackB;

    const VoiceHandle voiceA = subsystem.playMusicLayer("layerA", trackA, 1.0F, true, 1.0F);
    REQUIRE(voiceA.isValid());
    CHECK(backend.getVoice(voiceA)->volume == Approx(0.0F));

    subsystem.update(0.5F, scene);
    CHECK(backend.getVoice(voiceA)->volume == Approx(0.5F));

    subsystem.update(0.5F, scene);
    CHECK(backend.getVoice(voiceA)->volume == Approx(1.0F));

    const VoiceHandle voiceB = subsystem.crossfadeMusicLayers("layerA", "layerB", trackB, 0.9F, 1.0F, true);
    REQUIRE(voiceB.isValid());
    CHECK(backend.getVoice(voiceA)->volume == Approx(1.0F));
    CHECK(backend.getVoice(voiceB)->volume == Approx(0.0F));

    subsystem.update(0.5F, scene);
    CHECK(backend.getVoice(voiceA)->volume == Approx(0.5F));
    CHECK(backend.getVoice(voiceB)->volume == Approx(0.45F));
    CHECK(backend.getVoice(voiceA)->playing == true);

    subsystem.update(0.5F, scene);
    CHECK(backend.getVoice(voiceA)->volume == Approx(0.0F));
    CHECK(backend.getVoice(voiceA)->playing == false);
    CHECK(backend.getVoice(voiceB)->volume == Approx(0.9F));
}

TEST_CASE("Context-dependent music updates layers via direct call and EventBus", "[audio][context]")
{
    FakeAudioBackend backend;
    AudioSubsystem subsystem;
    subsystem.setBackend(&backend);
    EventBus eventBus;
    subsystem.bindEventBus(eventBus);
    Scene scene{1, "TestScene"};
    auto& level = scene.createLevel("TestLevel");
    scene.activateLevel(level);

    FakeAudioClip ambientClip;
    FakeAudioClip combatClip;

    const VoiceHandle ambient = subsystem.playMusicLayer("ambient", ambientClip, 1.0F, true, 0.0F);
    const VoiceHandle combat = subsystem.playMusicLayer("combat", combatClip, 0.0F, true, 0.0F);

    MusicContextProfile explorationProfile;
    explorationProfile.transitionDuration = 1.0F;
    explorationProfile.layerTargets["ambient"] = MusicLayerTarget{.volume = 1.0F, .stopIfZero = false};
    explorationProfile.layerTargets["combat"] = MusicLayerTarget{.volume = 0.0F, .stopIfZero = false};

    MusicContextProfile combatProfile;
    combatProfile.transitionDuration = 1.0F;
    combatProfile.layerTargets["ambient"] = MusicLayerTarget{.volume = 0.25F, .stopIfZero = false};
    combatProfile.layerTargets["combat"] = MusicLayerTarget{.volume = 1.0F, .stopIfZero = false};

    subsystem.configureMusicContext(MusicContext::Exploration, explorationProfile);
    subsystem.configureMusicContext(MusicContext::Combat, combatProfile);

    eventBus.publish(MusicContextChanged{.context = MusicContext::Combat, .transitionDuration = -1.0F});
    eventBus.dispatchPending();

    CHECK(subsystem.getMusicContext() == MusicContext::Combat);

    subsystem.update(0.5F, scene);
    CHECK(backend.getVoice(ambient)->volume == Approx(0.625F));
    CHECK(backend.getVoice(combat)->volume == Approx(0.5F));

    subsystem.update(0.5F, scene);
    CHECK(backend.getVoice(ambient)->volume == Approx(0.25F));
    CHECK(backend.getVoice(combat)->volume == Approx(1.0F));

    subsystem.setMusicContext(MusicContext::Exploration, 0.5F);
    CHECK(subsystem.getMusicContext() == MusicContext::Exploration);

    subsystem.update(0.5F, scene);
    CHECK(backend.getVoice(ambient)->volume == Approx(1.0F));
    CHECK(backend.getVoice(combat)->volume == Approx(0.0F));
}
