#pragma once

#include "runtime/Transform.h"
#include "utils/Vector2.h"

namespace engine::subsystems
{
    struct TransformData
    {
        Vector2 position;
        float rotation{0.0F};
        Vector2 scale;

        TransformData capture(const Transform& transform);
        void applyTo(Transform& transform) const;
    };
} // namespace engine::subsystems
