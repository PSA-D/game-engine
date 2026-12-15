#pragma once

#include "platform/IRenderer.h"

#include <memory>

namespace engine::backends
{
    struct SDL3RendererState;

    class SDL3Renderer final : public platform::IRenderer
    {
    public:
        SDL3Renderer(void* nativeWindow, bool vsync);
        ~SDL3Renderer() override;

        SDL3Renderer(const SDL3Renderer&) = delete;
        SDL3Renderer& operator=(const SDL3Renderer&) = delete;
        SDL3Renderer(SDL3Renderer&&) = delete;
        SDL3Renderer& operator=(SDL3Renderer&&) = delete;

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
