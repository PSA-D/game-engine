#pragma once

#include "platform/IRenderer.h"
#include "subsystems/assets/AssetManager.h"
#include "subsystems/render/CameraView.h"
#include "subsystems/render/Culler.h"
#include "subsystems/render/RenderQueue.h"
#include "utils/Color.h"

#include <vector>

namespace engine
{
    class Scene;
}

namespace engine::subsystems
{
    class RenderSubsystem
    {
    public:
        RenderSubsystem(platform::IRenderer& renderer, assets::AssetManager& assetManager) noexcept;

        void beginFrame();
        void submit(const RenderItem& item);
        void submitCamera(const CameraView& view);
        void render();
        void render(Scene& scene);
        void endFrame();
        void setClearColor(const Color& color) noexcept;

    private:
        platform::IRenderer& renderer;
        assets::AssetManager& assetManager;
        Color clearColor{};
        RenderQueue queue;
        std::vector<CameraView> cameras;
        Culler culler;
    };
} // namespace engine::subsystems
