#include "runtime/SpriteRenderer.h"

namespace engine
{
    SpriteRenderer::SpriteRenderer(GameObject& owner, TextureHandle textureHandle, SpriteDrawParams drawParams) noexcept
        : Component(owner)
        , texture(textureHandle)
        , params(drawParams)
    {
    }

    const SpriteDrawParams& SpriteRenderer::getDrawParams() const noexcept
    {
        return params;
    }
    void SpriteRenderer::setDrawParams(const SpriteDrawParams& drawParams) noexcept
    {
        params = drawParams;
    }

    void SpriteRenderer::setSourceRect(Rect rect) noexcept
    {
        params.sourceRect = rect;
    }

    void SpriteRenderer::setTextureHandle(TextureHandle textureHandle) noexcept
    {
        texture = textureHandle;
    }
    TextureHandle SpriteRenderer::getTextureHandle() const noexcept
    {
        return texture;
    }
} // namespace engine
