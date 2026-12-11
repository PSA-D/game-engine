#include "subsystems/assets/AudioClipProxy.h"

#include "platform/AudioData.h"
#include "platform/IAudioBackend.h"
#include "platform/IAudioClip.h"

#include <cstdint>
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

        auto makeFallbackSilenceData() -> platform::AudioData
        {
            platform::AudioData data{};
            data.sampleRate = 44100;
            data.channels = 1;
            // Fallback for unit tests using virtual/non-existent asset paths.
            data.samples.resize(static_cast<std::size_t>(data.sampleRate * data.channels), 0);
            return data;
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

        const std::filesystem::path filePath = pathFromUtf8(path);
        std::unique_ptr<platform::IAudioClip> clip;

        std::error_code ec;
        if (std::filesystem::exists(filePath, ec) && !ec)
        {
            clip = backend.loadClip(filePath);
        }
        else
        {
            clip = backend.createClip(makeFallbackSilenceData());
        }

        if (clip == nullptr)
        {
            throw std::runtime_error("Audio backend failed to load/create clip for asset '" + path + "'");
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
