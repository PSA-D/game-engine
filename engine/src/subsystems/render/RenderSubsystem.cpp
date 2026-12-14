#include "subsystems/render/RenderSubsystem.h"

#include "platform/DrawParams.h"
#include "runtime/Camera.h"
#include "runtime/Scene.h"
#include "runtime/SpriteRenderer.h"
#include "runtime/Transform.h"
#include "subsystems/assets/AssetManager.h"
#include "subsystems/assets/TextureProxy.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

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

    RenderSubsystem::RenderSubsystem(platform::IRenderer& rendererInterface,
                                     assets::AssetManager& assetManagerInterface) noexcept
        : renderer(rendererInterface)
        , assetManager(assetManagerInterface)
    {
    }

    void RenderSubsystem::beginFrame()
    {
        queue.clear();
        cameras.clear();
        renderer.clear(clearColor);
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
        const Vector2 outputSize = renderer.getOutputSize();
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
                if (item.texture == nullptr)
                {
                    throw std::logic_error("RenderQueue contains an item without a texture");
                }
                renderer.drawTexture(*item.texture, toDrawParams(item, camera, outputSize));
            }
        }

        // Maak de lijsten leeg, zodat niet de voorgaande lijst wordt meegenomen in de nieuwe scene.
        queue.clear();
        cameras.clear();
    }

    void RenderSubsystem::render(Scene& scene)
    {
        std::vector<CameraView> sceneCameras;
        std::vector<RenderItem> sceneItems;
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
            sceneCameras.push_back(view);
        }

        for (SpriteRenderer* sprite : scene.findComponents<SpriteRenderer>())
        {
            if (!sprite->isEnabled())
            {
                continue;
            }

            const SpriteDrawParams& params = sprite->getDrawParams();
            Transform& transform = sprite->getOwner().getTransform();
            if (!std::isfinite(params.pixelsPerUnit) || params.pixelsPerUnit <= 0.0F)
            {
                throw std::invalid_argument("Sprite pixelsPerUnit must be finite and greater than zero");
            }

            RenderItem item;
            item.texture = &assetManager.getTexture(sprite->getTextureHandle()).getReal();
            item.sourceRect = params.sourceRect;
            const Vector2 worldScale = transform.getWorldScale();
            const float cosine = std::cos(transform.getWorldRotation());
            const float sine = std::sin(transform.getWorldRotation());
            const float offsetX = params.destRect.position.x / params.pixelsPerUnit * worldScale.x;
            const float offsetY = params.destRect.position.y / params.pixelsPerUnit * worldScale.y;
            const Vector2 worldPosition = transform.getWorldPosition();
            item.position = {worldPosition.x + (cosine * offsetX) - (sine * offsetY),
                             worldPosition.y + (sine * offsetX) + (cosine * offsetY)};
            item.rotation = transform.getWorldRotation() + params.rotation;
            item.pivot = params.pivot;
            item.size = {params.destRect.size.x / params.pixelsPerUnit * std::abs(worldScale.x),
                         params.destRect.size.y / params.pixelsPerUnit * std::abs(worldScale.y)};
            item.flipX = params.flipX;
            item.flipY = params.flipY != (worldScale.y < 0.0F);
            item.tint = params.tint;
            item.sortingLayer = params.sortingLayer;
            item.orderInLayer = params.orderInLayer;
            sceneItems.push_back(item);
        }

        auto nextCameras = cameras;
        auto nextQueue = queue;
        nextCameras.insert(nextCameras.end(), sceneCameras.begin(), sceneCameras.end());
        for (const RenderItem& item : sceneItems)
        {
            nextQueue.add(item);
        }
        cameras = std::move(nextCameras);
        queue = std::move(nextQueue);
        render();
    }

    void RenderSubsystem::endFrame()
    {
        queue.clear();
        cameras.clear();
        renderer.present();
    }

    void RenderSubsystem::setClearColor(const Color& color) noexcept
    {
        clearColor = color;
    }
} // namespace engine::subsystems
