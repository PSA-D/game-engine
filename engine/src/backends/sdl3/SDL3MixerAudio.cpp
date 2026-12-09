#include "backends/sdl3/SDL3MixerAudio.h"

#include "backends/sdl3/SDL3AudioClip.h"

#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace engine::backends
{
    namespace
    {
        constexpr float MIN_PITCH = 0.01F;
        constexpr float MAX_PITCH = 100.0F;
        constexpr int MAX_CHANNELS = 8;

        // Een volume buiten 0 tot 1 (of geen getal) wordt teruggebracht naar dat bereik.
        auto clampVolume(float volume) -> float
        {
            if (!(volume > 0.0F))
                return 0.0F;
            return std::min(volume, 1.0F);
        }

        // Een ongeldige toonhoogte (nul, negatief of geen getal) wordt normaal (1).
        auto clampPitch(float pitch) -> float
        {
            if (!(pitch > 0.0F))
                return 1.0F;
            return std::clamp(pitch, MIN_PITCH, MAX_PITCH);
        }

        void logSdlError(const char* action)
        {
            SDL_Log("SDL3MixerAudio: %s mislukt: %s",
                    action, // NOLINT(cppcoreguidelines-pro-type-vararg)
                    SDL_GetError());
        }

        // Een stem is vrij als er nooit een geluid op stond, of als dat geluid afgelopen is.
        auto isFree(const VoiceSlot& slot) -> bool
        {
            return !slot.inUse || (!MIX_TrackPlaying(slot.track) && !MIX_TrackPaused(slot.track));
        }
    } // namespace

    SDL3MixerAudio::SDL3MixerAudio()
    {
        // De fabriek start SDL zelf. Het audiodeel starten we hier ook, zodat dit werkt ongeacht welke onderdelen de
        // fabriek aanzet.
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
        {
            throw std::runtime_error(std::string("SDL3MixerAudio: audio starten mislukt: ") + SDL_GetError());
        }

        // Bij een fout in de constructor draait de destructor niet, dus hier zelf opruimen.
        if (!MIX_Init())
        {
            const std::string message = SDL_GetError();
            SDL_QuitSubSystem(SDL_INIT_AUDIO);
            throw std::runtime_error("SDL3MixerAudio: SDL_mixer starten mislukt: " + message);
        }

        mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
        if (mixer == nullptr)
        {
            const std::string message = SDL_GetError();
            MIX_Quit();
            SDL_QuitSubSystem(SDL_INIT_AUDIO);
            throw std::runtime_error("SDL3MixerAudio: geluidsapparaat openen mislukt: " + message);
        }

        voices.reserve(MAX_VOICES);
    }

    SDL3MixerAudio::~SDL3MixerAudio()
    {
        MIX_DestroyMixer(mixer);
        // vernietigt ook alle stemmen (tracks)
        MIX_Quit();
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }

    std::unique_ptr<platform::IAudioClip> SDL3MixerAudio::createClip(const platform::AudioData& data)
    {
        const bool valid = data.sampleRate > 0 && data.channels > 0 && data.channels <= MAX_CHANNELS &&
                           !data.samples.empty() && data.samples.size() % static_cast<std::size_t>(data.channels) == 0;
        if (!valid)
        {
            SDL_Log("SDL3MixerAudio: geluid aanmaken mislukt: ongeldige audiodata.");
            // NOLINT(cppcoreguidelines-pro-type-vararg)
            return nullptr;
        }

        SDL_AudioSpec spec{};
        spec.format = SDL_AUDIO_S16;
        spec.channels = data.channels;
        spec.freq = data.sampleRate;

        MIX_Audio* audio =
            MIX_LoadRawAudio(mixer, data.samples.data(), data.samples.size() * sizeof(std::int16_t), &spec);
        if (audio == nullptr)
        {
            logSdlError("geluid aanmaken");
            return nullptr;
        }

        const auto frames = data.samples.size() / static_cast<std::size_t>(data.channels);
        const float duration = static_cast<float>(frames) / static_cast<float>(data.sampleRate);
        return std::make_unique<SDL3AudioClip>(audio, duration);
    }

    std::unique_ptr<platform::IAudioClip> SDL3MixerAudio::loadClip(const std::filesystem::path& path)
    {
        if (mixer == nullptr || path.empty())
        {
            return nullptr;
        }

        const auto utf8Path = path.u8string();
        const char* rawPath = reinterpret_cast<const char*>(utf8Path.c_str());

        constexpr bool predecode = true;
        MIX_Audio* audio = MIX_LoadAudio(mixer, rawPath, predecode);
        if (audio == nullptr)
        {
            logSdlError("geluid laden");
            return nullptr;
        }

        // Pas dit aan als SDL3AudioClip een andere constructor of eenheidsconversie voor duration gebruikt.
        const float duration = 0.0F;
        return std::make_unique<SDL3AudioClip>(audio, duration);
    }

    platform::VoiceHandle SDL3MixerAudio::play(const platform::IAudioClip& clip, float volume, float pitch, bool loop)
    {
        // Een clip van een andere backend kunnen we niet afspelen.
        const auto* sdlClip = dynamic_cast<const SDL3AudioClip*>(&clip);
        if (sdlClip == nullptr)
            return {};

        const auto index = acquireSlot();
        if (!index)
            return {};
        VoiceSlot& slot = voices[*index];

        // Een hergebruikte voice eerst stoppen, zodat er geen oud geluid doorloopt.
        MIX_StopTrack(slot.track, 0);
        slot.inUse = false;

        bool started = MIX_SetTrackAudio(slot.track, sdlClip->getAudio()) &&
                       MIX_SetTrackGain(slot.track, clampVolume(volume)) &&
                       MIX_SetTrackFrequencyRatio(slot.track, clampPitch(pitch));
        if (started)
        {
            // Zonder opties speelt het geluid één keer. -1 loops betekent oneindig herhalen.
            const SDL_PropertiesID options = SDL_CreateProperties();
            if (loop && options == 0)
            {
                started = false;
            }
            else
            {
                if (loop)
                    SDL_SetNumberProperty(options, MIX_PROP_PLAY_LOOPS_NUMBER, -1);
                started = MIX_PlayTrack(slot.track, options);
            }
            SDL_DestroyProperties(options); // 0 mag
        }
        if (!started)
        {
            logSdlError("geluid afspelen");
            return {};
        }

        slot.inUse = true;
        ++slot.generation;
        return platform::VoiceHandle{.id = static_cast<std::uint32_t>(*index + 1), .generation = slot.generation};
    }

    void SDL3MixerAudio::stop(platform::VoiceHandle voice)
    {
        VoiceSlot* slot = resolve(voice);
        if (slot == nullptr)
            return;

        MIX_StopTrack(slot->track, 0);
        slot->inUse = false;
        // de voice is vrij en de handle is niet meer geldig
    }

    void SDL3MixerAudio::setVoiceVolume(platform::VoiceHandle voice, float volume)
    {
        if (VoiceSlot* slot = resolve(voice))
            MIX_SetTrackGain(slot->track, clampVolume(volume));
    }

    void SDL3MixerAudio::pause(platform::VoiceHandle voice)
    {
        if (VoiceSlot* slot = resolve(voice))
            MIX_PauseTrack(slot->track);
    }

    void SDL3MixerAudio::resume(platform::VoiceHandle voice)
    {
        if (VoiceSlot* slot = resolve(voice))
            MIX_ResumeTrack(slot->track);
    }

    void SDL3MixerAudio::setMasterVolume(float volume)
    {
        masterVolume = clampVolume(volume);
        MIX_SetMixerGain(mixer, masterVolume);
    }

    std::optional<std::size_t> SDL3MixerAudio::acquireSlot()
    {
        // Eerst een voice hergebruiken waarvan het geluid afgelopen is.
        for (std::size_t index = 0; index < voices.size(); ++index)
        {
            if (isFree(voices[index]))
                return index;
        }

        // Anders een nieuwe voice maken, tot het maximum.
        if (voices.size() >= MAX_VOICES)
            return std::nullopt;

        MIX_Track* track = MIX_CreateTrack(mixer);
        if (track == nullptr)
        {
            logSdlError("stem aanmaken");
            return std::nullopt;
        }

        VoiceSlot slot;
        slot.track = track;
        voices.push_back(slot);
        return voices.size() - 1;
    }

    VoiceSlot* SDL3MixerAudio::resolve(platform::VoiceHandle voice)
    {
        if (voice.id == 0 || voice.id > voices.size())
            return nullptr;

        VoiceSlot& slot = voices[voice.id - 1];
        if (!slot.inUse || slot.generation != voice.generation)
            return nullptr;
        return &slot;
    }
} // namespace engine::backends
