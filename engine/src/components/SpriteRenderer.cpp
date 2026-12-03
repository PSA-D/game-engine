#include "components/SpriteRenderer.h"

namespace engine
{
    SpriteRenderer::SpriteRenderer(GameObject& owner, platform::ITexture& textureRef, DrawParams drawParams) noexcept
        : Component(owner)
        , texture(textureRef)
        , params(drawParams)
    {
    }

    platform::ITexture& SpriteRenderer::getTexture() const noexcept
    {
        return texture;
    }

    const DrawParams& SpriteRenderer::getDrawParams() const noexcept
    {
        return params;
    }

    void SpriteRenderer::setDrawParams(const DrawParams& drawParams) noexcept
    {
        params = drawParams;
    }
} // namespace engine
