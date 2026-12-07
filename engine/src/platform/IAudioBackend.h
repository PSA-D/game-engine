#pragma once

#include "IAudioClip.h"

#include <filesystem>
#include <memory>

namespace engine::platform
{
    // Laadt audio-assets; playback blijft de verantwoordelijkheid van het audio-subsystem.
    class IAudioBackend
    {
    public:
        virtual ~IAudioBackend() = default;

        [[nodiscard]] virtual std::unique_ptr<IAudioClip> loadClip(const std::filesystem::path& path) = 0;
    };
} // namespace engine::platform
