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

namespace engine::platform
{
    class NullRenderer final : public IRenderer
    {
    public:
        void clear(const Color&) override {}
        void drawTexture(const ITexture&, const DrawParams&) override {}
        void drawRect(const Rect&, const Color&, bool) override {}
        void present() override {}

        std::unique_ptr<ITexture> createTexture(const ImageData&) override
        {
            return nullptr;
        }

        [[nodiscard]] Vector2 getOutputSize() const override
        {
            return Vector2{};
        }

        [[nodiscard]] NativeHandles getNativeHandles() const noexcept override
        {
            return NativeHandles{};
        }
    };
} // namespace engine::platform::headless