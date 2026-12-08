#include "subsystems/render/RenderSubsystem.h"

#include "components/Camera.h"
#include "components/SpriteRenderer.h"
#include "core/facades/AssetsFacadeBinding.h"
#include "platform/DrawParams.h"
#include "runtime/Scene.h"
#include "runtime/Transform.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace engine::subsystems
{
    namespace
    {
        auto toDrawParams(const RenderItem& item, const CameraView& view, const Vector2& outputSize) -> DrawParams
        {
            const float viewportWidth = outputSize.x * view.viewport.size.x;
            const float viewportHeight = outputSize.y * view.viewport.size.y;
            const float viewportLeft = outputSize.x * view.viewport.position.x;
            const float viewportTop = outputSize.y * view.viewport.position.y;

            const float cameraCosine = std::cos(view.rotation);
            const float cameraSine = std::sin(view.rotation);
            const float relativeX = item.position.x - view.position.x;
            const float relativeY = item.position.y - view.position.y;
            const float cameraX = (cameraCosine * relativeX) + (cameraSine * relativeY);
            const float cameraY = (-cameraSine * relativeX) + (cameraCosine * relativeY);
            const float pixelWidth = item.size.x * view.zoom;
            const float pixelHeight = item.size.y * view.zoom;

            const float anchorX = viewportLeft + (viewportWidth * 0.5F) + (cameraX * view.zoom);
            const float anchorY = viewportTop + (viewportHeight * 0.5F) + (cameraY * view.zoom);

            DrawParams params;
            params.destRect = {{anchorX - (pixelWidth * item.pivot.x), anchorY - (pixelHeight * item.pivot.y)},
                               {pixelWidth, pixelHeight}};
            params.sourceRect = item.sourceRect;
            params.rotation = item.rotation - view.rotation;
            params.flipX = item.flipX;
            params.flipY = item.flipY;
            params.pivot = item.pivot;
            params.tint = item.tint;
            return params;
        }
    } // namespace

    RenderSubsystem::RenderSubsystem(platform::IRenderer& rendererInterface) noexcept
        : renderer(&rendererInterface)
    {
    }

    void RenderSubsystem::beginFrame()
    {
        queue.clear();
        cameras.clear();
        if (renderer != nullptr)
        {
            renderer->clear(clearColor);
        }
    }

    void RenderSubsystem::submit(const RenderItem& item)
    {
        queue.add(item);
    }

    void RenderSubsystem::submitCamera(const CameraView& view)
    {
        cameras.push_back(view);
    }

    void RenderSubsystem::render()
    {
        if (renderer == nullptr)
        {
            if (!queue.getItems().empty() || !cameras.empty())
            {
                throw std::logic_error("RenderSubsystem requires an IRenderer to draw submitted items");
            }
            return;
        }

        const Vector2 outputSize = renderer->getOutputSize();
        if (!std::isfinite(outputSize.x) || !std::isfinite(outputSize.y) || outputSize.x < 1.0F ||
            outputSize.y < 1.0F || static_cast<double>(outputSize.x) > std::numeric_limits<int>::max() ||
            static_cast<double>(outputSize.y) > std::numeric_limits<int>::max())
        {
            throw std::runtime_error("IRenderer returned an invalid output size");
        }

        const Size outputSizeInPixels{static_cast<int>(outputSize.x), static_cast<int>(outputSize.y)};
        std::stable_sort(cameras.begin(),
                         cameras.end(),
                         [](const CameraView& left, const CameraView& right)
                         { return left.priority < right.priority; });

        for (const CameraView& camera : cameras)
        {
            RenderQueue visibleQueue;
            for (const RenderItem& item : queue.getItems())
            {
                if (culler.isVisible(item, camera, outputSizeInPixels))
                {
                    visibleQueue.add(item);
                }
            }

            visibleQueue.sort();
            for (const RenderItem& item : visibleQueue.getItems())
            {
                renderer->drawTexture(*item.texture, toDrawParams(item, camera, outputSize));
            }
        }
    }

    void RenderSubsystem::render(Scene& scene)
    {
        for (Camera* camera : scene.findComponents<Camera>())
        {
            if (!camera->isEnabled())
            {
                continue;
            }

            Transform& transform = camera->getOwner().getTransform();
            CameraView view;
            view.position = transform.getWorldPosition();
            view.rotation = transform.getWorldRotation();
            view.zoom = camera->zoom;
            view.viewport = camera->viewport;
            view.priority = camera->priority;
            submitCamera(view);
        }

        for (SpriteRenderer* sprite : scene.findComponents<SpriteRenderer>())
        {
            if (!sprite->isEnabled())
            {
                continue;
            }

            const SpriteDrawParams& params = sprite->getDrawParams();
            Transform& transform = sprite->getOwner().getTransform();
            RenderItem item;
            item.texture = &getTextureForRendering(sprite->getTextureHandle());
            item.sourceRect = params.sourceRect;
            item.position = transform.getWorldPosition();
            item.position.x += params.destRect.position.x;
            item.position.y += params.destRect.position.y;
            item.rotation = transform.getWorldRotation() + params.rotation;
            item.pivot = params.pivot;
            item.size = params.destRect.size;
            item.flipX = params.flipX;
            item.flipY = params.flipY;
            item.tint = params.tint;
            submit(item);
        }

        render();
    }

    void RenderSubsystem::endFrame()
    {
        queue.clear();
        cameras.clear();
        if (renderer != nullptr)
        {
            renderer->present();
        }
    }

    void RenderSubsystem::setClearColor(const Color& color) noexcept
    {
        clearColor = color;
    }
} // namespace engine::subsystems
