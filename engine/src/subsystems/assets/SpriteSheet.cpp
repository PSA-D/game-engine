#include "subsystems/assets/SpriteSheet.h"

#include <cmath>
#include <limits>
#include <stdexcept>

namespace engine::subsystems::assets
{
    SpriteSheet::SpriteSheet(TextureHandle textureHandle, Vector2 size, int columnCount)
        : SpriteSheet(textureHandle, size, columnCount, size, {0.0F, 0.0F})
    {
    }

    SpriteSheet::SpriteSheet(
        TextureHandle textureHandle, Vector2 size, int columnCount, Vector2 sheetCellSize, Vector2 frameOffset)
        : texture(textureHandle)
        , frameSize(size)
        , cellSize(sheetCellSize)
        , cropOffset(frameOffset)
        , columns(columnCount)
    {
        if (!texture.isValid())
        {
            throw std::invalid_argument("SpriteSheet requires a valid texture handle");
        }
        if (!std::isfinite(frameSize.x) || !std::isfinite(frameSize.y) || frameSize.x <= 0.0F || frameSize.y <= 0.0F ||
            !std::isfinite(cellSize.x) || !std::isfinite(cellSize.y) || cellSize.x <= 0.0F || cellSize.y <= 0.0F ||
            columns <= 0)
        {
            throw std::invalid_argument("SpriteSheet frame and cell sizes and column count must be positive");
        }
        if (!std::isfinite(cropOffset.x) || !std::isfinite(cropOffset.y) || cropOffset.x < 0.0F ||
            cropOffset.y < 0.0F || cropOffset.x > cellSize.x || cropOffset.y > cellSize.y ||
            frameSize.x > cellSize.x - cropOffset.x || frameSize.y > cellSize.y - cropOffset.y)
        {
            throw std::invalid_argument("SpriteSheet crop must fit within its cell");
        }
    }

    Rect SpriteSheet::getFrameRect(std::size_t frameIndex) const
    {
        const std::size_t column = frameIndex % columns;
        const std::size_t row = frameIndex / columns;

        const double x = static_cast<double>(column) * cellSize.x + cropOffset.x;
        const double y = static_cast<double>(row) * cellSize.y + cropOffset.y;

        if (!std::isfinite(x) || !std::isfinite(y) || x > static_cast<double>(std::numeric_limits<int>::max()) ||
            y > static_cast<double>(std::numeric_limits<int>::max()))
        {
            throw std::out_of_range("SpriteSheet frame index is too large");
        }

        return {{static_cast<float>(x), static_cast<float>(y)}, frameSize};
    }

    TextureHandle SpriteSheet::getTextureHandle() const noexcept
    {
        return texture;
    }

} // namespace engine::subsystems::assets
