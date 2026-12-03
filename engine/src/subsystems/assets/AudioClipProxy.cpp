#include "subsystems/assets/AudioClipProxy.h"

#include <stdexcept>
#include <utility>

namespace engine::subsystems::assets
{
    AudioClipProxy::AudioClipProxy(std::string assetPath,
                                   std::filesystem::path assetResolvedPath,
                                   platform::IAudioBackend& assetBackend)
        : path(std::move(assetPath))
        , resolvedPath(std::move(assetResolvedPath))
        , backend(assetBackend)
    {
    }

    void AudioClipProxy::load() const
    {
        if (real != nullptr)
        {
            return;
        }

        auto clip = backend.loadClip(resolvedPath);
        if (clip == nullptr)
        {
            throw std::runtime_error("Audio backend returned a null clip for asset '" + path + "'");
        }
        real = std::move(clip);
    }

    void AudioClipProxy::unload() noexcept
    {
        real.reset();
    }

    bool AudioClipProxy::isLoaded() const noexcept
    {
        return real != nullptr;
    }

    float AudioClipProxy::getDuration() const
    {
        load();
        return real->getDuration();
    }

    platform::IAudioClip& AudioClipProxy::getReal() const
    {
        load();
        return *real;
    }

    const std::string& AudioClipProxy::getPath() const noexcept
    {
        return path;
    }

    AudioClipHandle AudioClipProxy::getHandle() const noexcept
    {
        return handle;
    }
} // namespace engine::subsystems::assets
