#pragma once

#include "runtime/AssetHandles.h"

#include <memory>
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
        mutable std::unique_ptr<platform::ITexture> real;
    };
} // namespace engine::subsystems::assets
