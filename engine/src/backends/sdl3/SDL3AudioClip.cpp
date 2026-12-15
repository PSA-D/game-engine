#include "backends/sdl3/SDL3AudioClip.h"

#include <SDL3_mixer/SDL_mixer.h>

namespace engine::backends
{
    SDL3AudioClip::SDL3AudioClip(MIX_Audio* audioData, float clipDuration)
        : audio(audioData)
        , duration(clipDuration)
    {
    }

    SDL3AudioClip::~SDL3AudioClip()
    {
        MIX_DestroyAudio(audio);
    }

    float SDL3AudioClip::getDuration() const
    {
        return duration;
    }

    MIX_Audio* SDL3AudioClip::getAudio() const
    {
        return audio;
    }
} // namespace engine::backends
