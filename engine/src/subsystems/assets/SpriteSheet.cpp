#include "subsystems/assets/SpriteSheet.h"

#include <cmath>
#include <limits>
#include <stdexcept>

namespace engine::subsystems::assets
{
    SpriteSheet::SpriteSheet(TextureHandle textureHandle, Vector2 size, int columnCount)
        : texture(textureHandle)
        , frameSize(size)
        , columns(columnCount)
    {
        if (!texture.isValid())
        {
            throw std::invalid_argument("SpriteSheet requires a valid texture handle");
        }
        if (!std::isfinite(frameSize.x) || !std::isfinite(frameSize.y) || frameSize.x <= 0.0F ||
            frameSize.y <= 0.0F || columns <= 0)
        {
            throw std::invalid_argument("SpriteSheet frame size and column count must be positive");
        }
    }

    Rect SpriteSheet::getFrameRect(std::size_t frameIndex) const
    {
        const std::size_t column = frameIndex % static_cast<std::size_t>(columns);
        const std::size_t row = frameIndex / static_cast<std::size_t>(columns);
        const float x = static_cast<float>(column) * frameSize.x;
        const float y = static_cast<float>(row) * frameSize.y;
        if (!std::isfinite(x) || !std::isfinite(y) ||
            x > static_cast<float>(std::numeric_limits<int>::max()) ||
            y > static_cast<float>(std::numeric_limits<int>::max()))
        {
            throw std::out_of_range("SpriteSheet frame index is too large");
        }
        return {{x, y}, frameSize};
    }

    TextureHandle SpriteSheet::getTexture() const noexcept
    {
        return texture;
    }

    const Vector2& SpriteSheet::getFrameSize() const noexcept
    {
        return frameSize;
    }

    int SpriteSheet::getColumns() const noexcept
    {
        return columns;
    }
} // namespace engine::subsystems::assets
