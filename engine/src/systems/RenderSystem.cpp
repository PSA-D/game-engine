#include "systems/RenderSystem.h"

#include "components/SpriteRenderer.h"
#include "core/facades/AssetsFacadeBinding.h"
#include "platform/DrawParams.h"
#include "runtime/GameObject.h"

namespace engine
{
    RenderSystem::RenderSystem(platform::IRenderer& rendererInterface) noexcept
        : renderer(rendererInterface)
    {
    }

    void RenderSystem::render(const std::vector<GameObject*>& gameObjects, const Color& clearColor)
    {
        renderer.clear(clearColor);
        for (GameObject* gameObject : gameObjects)
        {
            if (gameObject == nullptr)
            {
                continue;
            }

            SpriteRenderer* sprite = gameObject->getComponent<SpriteRenderer>();
            if (sprite != nullptr && sprite->isEnabled())
            {
                const SpriteDrawParams& spriteParams = sprite->getDrawParams();
                DrawParams params;
                params.destRect = spriteParams.destRect;
                params.sourceRect = spriteParams.sourceRect;
                params.rotation = spriteParams.rotation;
                params.flipX = spriteParams.flipX;
                params.flipY = spriteParams.flipY;
                params.pivot = spriteParams.pivot;
                params.tint = spriteParams.tint;
                renderer.drawTexture(getTextureForRendering(sprite->getTextureHandle()), params);
            }
        }
        renderer.present();
    }
} // namespace engine
