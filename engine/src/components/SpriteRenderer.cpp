#include "components/SpriteRenderer.h"

namespace engine
{
    SpriteRenderer::SpriteRenderer(GameObject& owner, TextureHandle textureHandle, SpriteDrawParams drawParams) noexcept
        : Component(owner)
        , texture(textureHandle)
        , params(drawParams)
    {
    }

    TextureHandle SpriteRenderer::getTextureHandle() const noexcept
    {
        return texture;
    }

    const SpriteDrawParams& SpriteRenderer::getDrawParams() const noexcept
    {
        return params;
    }

    void SpriteRenderer::setDrawParams(const SpriteDrawParams& drawParams) noexcept
    {
        params = drawParams;
    }
} // namespace engine
