#pragma once

#include "platform/VoiceHandle.h"

namespace engine::subsystems
{
    struct MusicInstance
    {
        platform::VoiceHandle voice;

        float volume{1.0F};

        float fadeFrom{0.0F};
        float fadeTo{0.0F};
        float fadeDuration{0.0F};
        float fadeElapsed{0.0F};

        bool stopWhenFaded{false};
    };
} // namespace engine::subsystems
