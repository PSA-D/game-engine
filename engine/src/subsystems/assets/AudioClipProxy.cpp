#include "subsystems/assets/AudioClipProxy.h"

#include "platform/IAudioBackend.h"
#include "platform/IAudioClip.h"

#include <filesystem>
#include <stdexcept>
#include <utility>

namespace engine::subsystems::assets
{
    namespace
    {
        auto pathFromUtf8(const std::string& path) -> std::filesystem::path
        {
            std::u8string encodedPath;
            encodedPath.reserve(path.size());
            for (const char character : path)
            {
                encodedPath.push_back(static_cast<char8_t>(static_cast<unsigned char>(character)));
            }
            return std::filesystem::path{encodedPath};
        }
    } // namespace

    AudioClipProxy::AudioClipProxy(std::string assetPath, platform::IAudioBackend& assetBackend)
        : path(std::move(assetPath))
        , backend(assetBackend)
    {
    }

    AudioClipProxy::~AudioClipProxy() = default;

    void AudioClipProxy::load() const
    {
        if (real != nullptr)
        {
            return;
        }

        auto clip = backend.loadClip(pathFromUtf8(path));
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

} // namespace engine::subsystems::assets
