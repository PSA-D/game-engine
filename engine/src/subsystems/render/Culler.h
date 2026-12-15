#pragma once

#include "subsystems/render/CameraView.h"
#include "subsystems/render/RenderItem.h"
#include "utils/Size.h"

namespace engine::subsystems
{
    class Culler
    {
    public:
        [[nodiscard]] bool isVisible(const RenderItem& item,
                                     const CameraView& view,
                                     const Size& outputSize) const noexcept;
    };
} // namespace engine::subsystems
