#pragma once

#include "platform/DrawParams.h"
#include "platform/IRenderer.h"
#include "platform/ITexture.h"
#include "platform/ImageData.h"
#include "platform/NativeHandles.h"
#include "utils/Color.h"
#include "utils/Rect.h"
#include "utils/Vector2.h"

#include <memory>

struct SDL_Renderer;

namespace engine::backends
{
    using engine::platform::IRenderer;
    using engine::platform::ITexture;
    using engine::platform::NativeHandles;

    class SDL3Window;

    class SDL3Renderer final : public IRenderer
    {
    public:
        explicit SDL3Renderer(SDL3Window& window);
        ~SDL3Renderer() override = default;

        void clear(const Color& color) override;
        void drawTexture(const ITexture& texture, const DrawParams& params) override;
        void drawRect(const Rect& rect, const Color& color, bool filled) override;
        void present() override;
        std::unique_ptr<ITexture> createTexture(const ImageData& data) override;
        [[nodiscard]] Vector2 getOutputSize() const override;
        [[nodiscard]] NativeHandles getNativeHandles() const noexcept override;

    private:
        SDL_Renderer* renderer_ = nullptr;
        SDL3Window& window_;
    };
} // namespace engine::backends
