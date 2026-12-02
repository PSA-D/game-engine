#pragma once

#include "subsystems/animation/ITween.h"

#include <cstdint>
#include <memory>

namespace engine::subsystems
{
    struct TweenSlot
    {
        std::unique_ptr<ITween> tween;

        std::uint32_t generation{0};

        bool occupied{false};
    };
} // namespace engine::subsystems
