#pragma once

#include "platform/IAudioBackend.h"
#include "runtime/AssetHandles.h"

#include <filesystem>
#include <memory>
#include <string>

namespace engine::subsystems::assets
{
    class AssetManager;

    class AudioClipProxy
    {
    public:
        AudioClipProxy(std::string path, std::filesystem::path resolvedPath, platform::IAudioBackend& backend);

        void load() const;
        void unload() noexcept;
        [[nodiscard]] bool isLoaded() const noexcept;
        [[nodiscard]] float getDuration() const;
        [[nodiscard]] platform::IAudioClip& getReal() const;
        [[nodiscard]] const std::string& getPath() const noexcept;
        [[nodiscard]] AudioClipHandle getHandle() const noexcept;

    private:
        friend class AssetManager;

        std::string path;
        std::filesystem::path resolvedPath;
        platform::IAudioBackend& backend;
        mutable std::unique_ptr<platform::IAudioClip> real;
        AudioClipHandle handle;
    };
} // namespace engine::subsystems::assets
