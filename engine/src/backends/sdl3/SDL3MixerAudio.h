#pragma once

#include "backends/sdl3/VoiceSlot.h"
#include "platform/AudioData.h"
#include "platform/IAudioBackend.h"
#include "platform/IAudioClip.h"
#include "platform/VoiceHandle.h"

#include <filesystem>
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

struct MIX_Mixer;

namespace engine::backends
{
    // Speelt geluid af met SDL3_mixer.
    //
    // Eigenaarschap en levensduur:
    // - Gemaakt door SDL3PlatformFactory::createAudioBackend(). De aanroeper bezit hem.
    // - Moet vernietigd worden ná alle clips die hij heeft aangemaakt, en vóór de factory.
    // - Moet op de hoofdthread gemaakt en vernietigd worden (eis van SDL_mixer).
    class SDL3MixerAudio final : public platform::IAudioBackend
    {
    public:
        // Hoeveel geluiden er tegelijk kunnen klinken.
        static constexpr std::size_t MAX_VOICES = 64;

        // Gooit std::runtime_error als SDL_mixer of het geluidsapparaat niet gestart kan worden.
        SDL3MixerAudio();
        ~SDL3MixerAudio() override;
        SDL3MixerAudio(const SDL3MixerAudio&) = delete;
        auto operator=(const SDL3MixerAudio&) -> SDL3MixerAudio& = delete;
        SDL3MixerAudio(SDL3MixerAudio&&) = delete;
        auto operator=(SDL3MixerAudio&&) -> SDL3MixerAudio& = delete;

        // Verwacht 16-bit PCM, kanalen afwisselend (zie AudioData). SDL_mixer kopieert de data.
        // Geeft nullptr bij ongeldige data.
        [[nodiscard]] std::unique_ptr<platform::IAudioClip> createClip(const platform::AudioData& data) override;
        [[nodiscard]] std::unique_ptr<platform::IAudioClip> loadClip(const std::filesystem::path& path) override;

        // volume: 0 tot 1. pitch: frequentieverhouding tussen 0,01 en 100, waarbij 1 normaal is en 2 een octaaf hoger.
        // SDL_mixer past toonhoogte en snelheid samen aan, dus 2 is ook twee keer zo snel.
        // Geeft een ongeldige handle als het geluid niet start.
        platform::VoiceHandle play(const platform::IAudioClip& clip, float volume, float pitch, bool loop) override;

        void stop(platform::VoiceHandle voice) override;
        void setVoiceVolume(platform::VoiceHandle voice, float volume) override;
        void pause(platform::VoiceHandle voice) override;
        void resume(platform::VoiceHandle voice) override;

        // Volume van alles samen, 0 tot 1.
        void setMasterVolume(float volume) override;

    private:
        // Zoekt een vrije voice, of maakt een nieuwe als er nog ruimte is.
        [[nodiscard]] std::optional<std::size_t> acquireSlot();
        // nullptr bij een ongeldige of verouderde handle.
        [[nodiscard]] VoiceSlot* resolve(platform::VoiceHandle voice);

        MIX_Mixer* mixer{nullptr};
        std::vector<VoiceSlot> voices;
        float masterVolume{1.0F};
    };
} // namespace engine::backends
