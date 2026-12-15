#pragma once

#include <cstdint>
#include <vector>

namespace engine::platform
{
    // Gedecodeerd geluid: 16-bit PCM, de kanalen afwisselend (bij stereo: links, rechts, links, rechts, ...).
    // Het aantal samples is een veelvoud van het aantal kanalen.
    struct AudioData
    {
        int sampleRate{0};
        // in Hz, bijvoorbeeld 44100
        int channels{0};
        // 1 = mono, 2 = stereo
        std::vector<std::int16_t> samples;
    };
} // namespace engine::platform
