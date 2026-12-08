#pragma once

#include "platform/IAudioClip.h"

struct MIX_Audio;

namespace engine::backends
{
    // Een geladen geluid van SDL_mixer.
    //
    // Eigenaarschap en levensduur:
    // - De clip bezit de MIX_Audio en geeft hem vrij bij het vernietigen. SDL_mixer telt de verwijzingen,
    // dus een geluid dat nog klinkt, speelt gewoon uit.
    // - Moet vernietigd worden vóór de SDL3MixerAudio die hem heeft gemaakt.
    // Daarna is de MIX_Audio door SDL_mixer al opgeruimd.
    class SDL3AudioClip final : public platform::IAudioClip
    {
    public:
        SDL3AudioClip(MIX_Audio* audioData, float clipDuration);
        ~SDL3AudioClip() override;
        SDL3AudioClip(const SDL3AudioClip&) = delete;
        auto operator=(const SDL3AudioClip&) -> SDL3AudioClip& = delete;
        SDL3AudioClip(SDL3AudioClip&&) = delete;
        auto operator=(SDL3AudioClip&&) -> SDL3AudioClip& = delete;

        [[nodiscard]] float getDuration() const override;

        // Voor SDL3MixerAudio. De pointer blijft van de clip.
        [[nodiscard]] MIX_Audio* getAudio() const;

    private:
        MIX_Audio* audio;
        float duration;
    };
} // namespace engine::backends
