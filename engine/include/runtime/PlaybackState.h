#pragma once

#include <cstdint>

namespace engine
{
    enum class PlaybackState : std::uint8_t

    {
        Stopped,
        Playing,
        Paused,
        Finished
    };
} // namespace engine


