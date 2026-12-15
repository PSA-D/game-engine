#include "backends/sdl3/SDL3ImageLoader.h"

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>

namespace engine::backends
{
    ImageData SDL3ImageLoader::loadImage(const std::string& path) const
    {
        SDL_IOStream* stream = SDL_IOFromFile(path.c_str(), "rb");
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
        if (width > std::numeric_limits<std::size_t>::max() / height / 4U || rgbaSurface->pitch < rgbaSurface->w * 4 ||
            rgbaSurface->pixels == nullptr)
        {
            throw std::runtime_error("Texture pixel data is invalid: " + path);
        }

        ImageData decodedImage;
        decodedImage.width = rgbaSurface->w;
        decodedImage.height = rgbaSurface->h;
        const std::size_t rowBytes = width * 4U;
        decodedImage.pixels.resize(rowBytes * height);

        const bool mustUnlock = SDL_MUSTLOCK(rgbaSurface.get());
        if (mustUnlock && !SDL_LockSurface(rgbaSurface.get()))
        {
            throw std::runtime_error("Could not lock texture '" + path + "': " + SDL_GetError());
        }

        const auto* source = static_cast<const std::uint8_t*>(rgbaSurface->pixels);
        for (std::size_t row = 0; row < height; ++row)
        {
            const auto* sourceRow = source + (row * static_cast<std::size_t>(rgbaSurface->pitch));
            auto* destinationRow = decodedImage.pixels.data() + (row * rowBytes);
            std::copy_n(sourceRow, rowBytes, destinationRow);
        }

        if (mustUnlock)
        {
            SDL_UnlockSurface(rgbaSurface.get());
        }

        return decodedImage;
    }
} // namespace engine::backends
