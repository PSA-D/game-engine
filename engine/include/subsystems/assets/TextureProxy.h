#pragma once

#include "platform/IRenderer.h"
#include "runtime/AssetHandles.h"

#include <filesystem>
#include <memory>
#include <string>

namespace engine::subsystems::assets
{
    class AssetManager;

    class TextureProxy
    {
    public:
        TextureProxy(std::string path, std::filesystem::path resolvedPath, platform::IRenderer& renderer);

        void load() const;
        void unload() noexcept;
        [[nodiscard]] bool isLoaded() const noexcept;
        [[nodiscard]] int getWidth() const;
        [[nodiscard]] int getHeight() const;
        [[nodiscard]] platform::ITexture& getReal() const;
        [[nodiscard]] const std::string& getPath() const noexcept;
        [[nodiscard]] TextureHandle getHandle() const noexcept;

    private:
        friend class AssetManager;

        std::string path;
        std::filesystem::path resolvedPath;
        platform::IRenderer& renderer;
        mutable std::unique_ptr<platform::ITexture> real;
        TextureHandle handle;
    };
} // namespace engine::subsystems::assets
