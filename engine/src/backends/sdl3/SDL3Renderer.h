#pragma once

#include "platform/IRenderer.h"

#include <memory>

namespace engine::backends
{
    class SDL3Window;

    struct SDL3RendererState;

    class SDL3Renderer final : public platform::IRenderer
    {
    public:
        explicit SDL3Renderer(SDL3Window& window);
        ~SDL3Renderer() override;

        void clear(const Color& color) override;
        void drawTexture(const platform::ITexture& texture, const DrawParams& params) override;
        void drawRect(const Rect& rect, const Color& color, bool filled) override;
        void present() override;
        std::unique_ptr<platform::ITexture> createTexture(const ImageData& data) override;
        [[nodiscard]] Vector2 getOutputSize() const override;
        [[nodiscard]] platform::NativeHandles getNativeHandles() const noexcept override;

    private:
        void* window{nullptr};
        std::shared_ptr<SDL3RendererState> rendererState;
    };
} // namespace engine::backends
