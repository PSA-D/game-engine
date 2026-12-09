#pragma once

#include <cstdint>

namespace engine
{
    enum class AudioCategory : std::uint8_t
    {
        Master,
        Music,
        Sfx
    };
} // namespace engine
