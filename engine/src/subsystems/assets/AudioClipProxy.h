#pragma once

#include "runtime/AssetHandles.h"

#include <memory>
#include <string>

namespace engine::platform
{
    class IAudioBackend;
    class IAudioClip;
} // namespace engine::platform

namespace engine::subsystems::assets
{
    class AudioClipProxy
    {
    public:
        AudioClipProxy(std::string path, platform::IAudioBackend& backend);
        ~AudioClipProxy();

        void load() const;
        void unload() noexcept;
        [[nodiscard]] bool isLoaded() const noexcept;
        [[nodiscard]] float getDuration() const;
        [[nodiscard]] platform::IAudioClip& getReal() const;

    private:
        std::string path;
        platform::IAudioBackend& backend;
        mutable std::unique_ptr<platform::IAudioClip> real;
    };
} // namespace engine::subsystems::assets
