#pragma once

#include "platform/ImageData.h"
#include "runtime/AssetHandles.h"

#include <memory>
#include <optional>
#include <string>

namespace engine::platform
{
    class IRenderer;
    class ITexture;
} // namespace engine::platform

namespace engine::subsystems::assets
{
    class TextureProxy
    {
    public:
        TextureProxy(std::string path, platform::IRenderer& renderer);
        TextureProxy(ImageData image, platform::IRenderer& renderer);
        ~TextureProxy();

        void load() const;
        void unload() noexcept;
        [[nodiscard]] bool isLoaded() const noexcept;
        [[nodiscard]] int getWidth() const;
        [[nodiscard]] int getHeight() const;
        [[nodiscard]] platform::ITexture& getReal() const;

    private:
        std::string path;
        platform::IRenderer& renderer;
        mutable std::optional<ImageData> image;
        mutable std::unique_ptr<platform::ITexture> real;
    };
} // namespace engine::subsystems::assets
