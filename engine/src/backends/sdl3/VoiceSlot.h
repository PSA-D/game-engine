#pragma once

#include <cstdint>

struct MIX_Track;

namespace engine::backends
{
    struct VoiceSlot
    {
        MIX_Track* track{nullptr};
        std::uint32_t generation{0};
        bool inUse{false};
    };
} // namespace engine::backends
