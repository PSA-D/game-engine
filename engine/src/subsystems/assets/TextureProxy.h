#pragma once

#include "platform/ImageData.h"

#include <memory>
#include <optional>
#include <string>

namespace engine::platform
{
    class IRenderer;
    class IImageLoader;
    class ITexture;
} // namespace engine::platform

namespace engine::subsystems::assets
{
    class TextureProxy
    {
    public:
        TextureProxy(std::string path, platform::IRenderer& renderer, platform::IImageLoader& imageLoader);
        TextureProxy(ImageData image, platform::IRenderer& renderer, platform::IImageLoader& imageLoader);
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
        platform::IImageLoader& imageLoader;
        mutable std::optional<ImageData> image;
        mutable std::unique_ptr<platform::ITexture> real;
    };
} // namespace engine::subsystems::assets
