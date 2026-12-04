#pragma once

#include "utils/Color.h"
#include "utils/Rect.h"
#include "utils/Vector2.h"

namespace engine
{
    struct DrawParams
    {
        Rect destRect{};
        Rect sourceRect{};
        float rotation{0.0F};
        bool flipX{false};
        bool flipY{false};
        Vector2 pivot{0.5F, 0.5F};
        Color tint{255, 255, 255, 255};
    };
} // namespace engine
