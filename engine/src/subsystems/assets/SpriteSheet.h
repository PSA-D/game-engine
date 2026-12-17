#pragma once

#include "runtime/AssetHandles.h"
#include "utils/Rect.h"
#include "utils/Vector2.h"

#include <cstddef>

namespace engine::subsystems::assets
{
    // Een sheet met meerdere Sprites erop.
    // Deze is nodig voor de AnimationClip.
    // Via `getFrameRect()` kan een losse frame worden opgehaald.
    class SpriteSheet
    {
    public:
        SpriteSheet(TextureHandle texture, Vector2 frameSize, int columns);
        SpriteSheet(TextureHandle texture, Vector2 frameSize, int columns, Vector2 cellSize, Vector2 cropOffset);

        // Haalt de gegevens op van een frame in de SpriteSheet
        [[nodiscard]] Rect getFrameRect(std::size_t frameIndex) const;
        [[nodiscard]] TextureHandle getTextureHandle() const noexcept;

    private:
        TextureHandle texture;
        Vector2 frameSize;
        Vector2 cellSize;
        Vector2 cropOffset;
        int columns;
    };
} // namespace engine::subsystems::assets
