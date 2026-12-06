#pragma once

#include "../runtime/AudioCategory.h"

namespace engine
{
    class AudioFacade
    {
    public:
        AudioFacade() = delete;

        static void setVolume(AudioCategory category, float volume);

        [[nodiscard]]
        static float getVolume(AudioCategory category);

        static void setMuted(
            AudioCategory category,
            bool muted);

        [[nodiscard]]
        static bool isMuted(
            AudioCategory category);

        static void stopAll();
    };
}