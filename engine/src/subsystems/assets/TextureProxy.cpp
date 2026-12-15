#include "subsystems/assets/TextureProxy.h"

#include "platform/IImageLoader.h"
#include "platform/IRenderer.h"
#include "platform/ITexture.h"
#include "platform/ImageData.h"

#include <stdexcept>
#include <string>
#include <utility>

namespace engine::subsystems::assets
{
    TextureProxy::TextureProxy(std::string assetPath,
                               platform::IRenderer& assetRenderer,
                               platform::IImageLoader& assetImageLoader)
        : path(std::move(assetPath))
        , renderer(assetRenderer)
        , imageLoader(assetImageLoader)
    {
    }

    TextureProxy::TextureProxy(ImageData imageData,
                               platform::IRenderer& assetRenderer,
                               platform::IImageLoader& assetImageLoader)
        : renderer(assetRenderer)
        , imageLoader(assetImageLoader)
        , image(std::move(imageData))
    {
    }

    TextureProxy::~TextureProxy() = default;

    void TextureProxy::load() const
    {
        if (real != nullptr)
        {
            return;
        }

        if (image)
        {
            auto texture = renderer.createTexture(*image);
            if (texture == nullptr)
            {
                throw std::runtime_error("Renderer returned a null texture for generated asset");
            }
            real = std::move(texture);
            return;
        }

        ImageData decodedImage = imageLoader.loadImage(path);
        auto texture = renderer.createTexture(decodedImage);
        if (texture == nullptr)
        {
            throw std::runtime_error("Renderer returned a null texture for asset '" + path + "'");
        }
        real = std::move(texture);
    }

    void TextureProxy::unload() noexcept
    {
        real.reset();
    }

    bool TextureProxy::isLoaded() const noexcept
    {
        return real != nullptr;
    }

    int TextureProxy::getWidth() const
    {
        load();
        return real->getWidth();
    }

    int TextureProxy::getHeight() const
    {
        load();
        return real->getHeight();
    }

    platform::ITexture& TextureProxy::getReal() const
    {
        load();
        return *real;
    }

} // namespace engine::subsystems::assets
