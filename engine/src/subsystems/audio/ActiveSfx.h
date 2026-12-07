#pragma once

#include "platform/VoiceHandle.h"

namespace engine::subsystems
{
    struct ActiveSfx
    {
        platform::VoiceHandle voice;

        float volume{1.0F};
        float remaining{0.0F};
    };
} // namespace engine::subsystems
