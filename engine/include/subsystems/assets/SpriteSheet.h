#pragma once

#include "runtime/AssetHandles.h"
#include "utils/Rect.h"
#include "utils/Vector2.h"

#include <cstddef>

namespace engine::subsystems::assets
{
    class SpriteSheet
    {
    public:
        SpriteSheet(TextureHandle texture, Vector2 frameSize, int columns);

        [[nodiscard]] Rect getFrameRect(std::size_t frameIndex) const;
        [[nodiscard]] TextureHandle getTexture() const noexcept;
        [[nodiscard]] const Vector2& getFrameSize() const noexcept;
        [[nodiscard]] int getColumns() const noexcept;

    private:
        TextureHandle texture;
        Vector2 frameSize;
        int columns;
    };
} // namespace engine::subsystems::assets
