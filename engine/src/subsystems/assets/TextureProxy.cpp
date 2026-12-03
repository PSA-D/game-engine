#include "subsystems/assets/TextureProxy.h"

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace engine::subsystems::assets
{
    TextureProxy::TextureProxy(std::string assetPath,
                               std::filesystem::path assetResolvedPath,
                               platform::IRenderer& assetRenderer)
        : path(std::move(assetPath))
        , resolvedPath(std::move(assetResolvedPath))
        , renderer(assetRenderer)
    {
    }

    void TextureProxy::load() const
    {
        if (real != nullptr)
        {
            return;
        }

        const auto utf8Path = resolvedPath.u8string();
        SDL_IOStream* stream = SDL_IOFromFile(reinterpret_cast<const char*>(utf8Path.c_str()), "rb");
        if (stream == nullptr)
        {
            throw std::runtime_error("Could not open texture '" + path + "': " + SDL_GetError());
        }

        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> loadedSurface{IMG_Load_IO(stream, true),
                                                                                 SDL_DestroySurface};
        if (loadedSurface == nullptr)
        {
            throw std::runtime_error("Could not decode texture '" + path + "': " + SDL_GetError());
        }

        if (loadedSurface->w <= 0 || loadedSurface->h <= 0 || loadedSurface->w > std::numeric_limits<int>::max() / 4)
        {
            throw std::runtime_error("Texture has invalid dimensions: " + path);
        }

        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> rgbaSurface{
            SDL_ConvertSurface(loadedSurface.get(), SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface};
        if (rgbaSurface == nullptr)
        {
            throw std::runtime_error("Could not convert texture '" + path + "': " + SDL_GetError());
        }

        const std::size_t width = static_cast<std::size_t>(rgbaSurface->w);
        const std::size_t height = static_cast<std::size_t>(rgbaSurface->h);
        if (width > std::numeric_limits<std::size_t>::max() / height / 4U ||
            rgbaSurface->pitch < rgbaSurface->w * 4 || rgbaSurface->pixels == nullptr)
        {
            throw std::runtime_error("Texture pixel data is invalid: " + path);
        }

        ImageData image;
        image.width = rgbaSurface->w;
        image.height = rgbaSurface->h;
        const std::size_t rowBytes = width * 4U;
        image.pixels.resize(rowBytes * height);

        const bool mustUnlock = SDL_MUSTLOCK(rgbaSurface.get());
        if (mustUnlock && !SDL_LockSurface(rgbaSurface.get()))
        {
            throw std::runtime_error("Could not lock texture '" + path + "': " + SDL_GetError());
        }

        const auto* source = static_cast<const std::uint8_t*>(rgbaSurface->pixels);
        for (std::size_t row = 0; row < height; ++row)
        {
            const auto* sourceRow = source + (row * static_cast<std::size_t>(rgbaSurface->pitch));
            auto* destinationRow = image.pixels.data() + (row * rowBytes);
            std::copy_n(sourceRow, rowBytes, destinationRow);
        }

        if (mustUnlock)
        {
            SDL_UnlockSurface(rgbaSurface.get());
        }

        auto texture = renderer.createTexture(image);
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

    const std::string& TextureProxy::getPath() const noexcept
    {
        return path;
    }

    TextureHandle TextureProxy::getHandle() const noexcept
    {
        return handle;
    }
} // namespace engine::subsystems::assets
