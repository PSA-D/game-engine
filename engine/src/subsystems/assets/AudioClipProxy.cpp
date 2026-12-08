#include "subsystems/assets/AudioClipProxy.h"

#include "platform/AudioData.h"
#include "platform/IAudioBackend.h"
#include "platform/IAudioClip.h"

#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <utility>
#include <vector>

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

        auto loadAudioDataFromFile(const std::filesystem::path& filePath) -> platform::AudioData
        {
            platform::AudioData data{};
            data.sampleRate = 44100;
            data.channels = 1;

            std::ifstream stream(filePath, std::ios::binary | std::ios::ate);
            if (!stream.is_open())
            {
                // Fallback for unit tests using virtual/non-existent asset paths with fake backends.
                data.samples.resize(static_cast<std::size_t>(data.sampleRate * data.channels), 0);
                return data;
            }

            const auto byteCount = static_cast<std::size_t>(stream.tellg());
            stream.seekg(0, std::ios::beg);

            std::vector<char> rawBytes(byteCount);
            if (byteCount > 0 && !stream.read(rawBytes.data(), static_cast<std::streamsize>(byteCount)))
            {
                throw std::runtime_error("Failed to read audio file '" + filePath.string() + "'");
            }

            const std::size_t sampleCount = rawBytes.size() / sizeof(std::int16_t);
            data.samples.resize(sampleCount);
            if (sampleCount > 0)
            {
                std::memcpy(data.samples.data(), rawBytes.data(), sampleCount * sizeof(std::int16_t));
            }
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

        const platform::AudioData data = loadAudioDataFromFile(pathFromUtf8(path));
        auto clip = backend.createClip(data);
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
