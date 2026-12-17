#include "subsystems/assets/AssetManager.h"

#include "platform/IImageLoader.h"
#include "platform/IPlatformPaths.h"
#include "platform/ImageData.h"
#include "subsystems/assets/AnimationClip.h"
#include "subsystems/assets/AudioClipProxy.h"
#include "subsystems/assets/SpriteSheet.h"
#include "subsystems/assets/TextureProxy.h"

#include <cmath>
#include <fstream>
#include <limits>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace engine::subsystems::assets
{
    namespace
    {
        using Json = nlohmann::json;
        constexpr std::string_view memoryTexturePrefix{"<memory>/"};

        auto toUtf8Path(const std::filesystem::path& path) -> std::string
        {
            const auto utf8Path = path.u8string();
            return {reinterpret_cast<const char*>(utf8Path.data()), utf8Path.size()};
        }

        auto readAnimationMetadata(const std::filesystem::path& path) -> Json
        {
            std::ifstream input(path, std::ios::binary);
            if (!input.is_open())
            {
                throw std::runtime_error("Could not open animation metadata: " + path.string());
            }

            Json metadata;
            input >> metadata;
            if (!metadata.is_object())
            {
                throw std::invalid_argument("Animation metadata must be a JSON object: " + path.string());
            }
            return metadata;
        }

        Vector2 readVector2(const Json& value, std::string_view property, const std::string& cacheKey)
        {
            if (!value.is_array() || value.size() != 2)
            {
                throw std::invalid_argument("Animation " + std::string{property} + " must contain [x, y]: " + cacheKey);
            }

            return {value.at(0).get<float>(), value.at(1).get<float>()};
        }
    } // namespace

    AssetManager::AssetManager(platform::IRenderer& assetRenderer,
                               platform::IImageLoader& assetImageLoader,
                               platform::IAudioBackend& assetAudioBackend,
                               const platform::IPlatformPaths& assetPaths)
        : renderer(assetRenderer)
        , imageLoader(assetImageLoader)
        , audioBackend(&assetAudioBackend)
        , paths(assetPaths)
    {
    }

    AssetManager::AssetManager(platform::IRenderer& assetRenderer,
                               platform::IImageLoader& assetImageLoader,
                               const platform::IPlatformPaths& assetPaths)
        : renderer(assetRenderer)
        , imageLoader(assetImageLoader)
        , audioBackend(nullptr)
        , paths(assetPaths)
    {
    }

    AssetManager::~AssetManager() = default;

    TextureHandle AssetManager::loadTexture(const std::string& path)
    {
        std::string cacheKey;
        const auto resolvedPath = resolvePath(path, cacheKey);
        if (const auto existing = textures.find(cacheKey))
        {
            return *existing;
        }

        auto proxy = std::make_unique<TextureProxy>(toUtf8Path(resolvedPath), renderer, imageLoader);
        return textures.add(cacheKey, std::move(proxy));
    }

    TextureHandle AssetManager::createTexture(TextureData data)
    {
        if (data.width <= 0 || data.height <= 0)
        {
            throw std::invalid_argument("Texture dimensions must be positive");
        }

        const auto width = static_cast<std::size_t>(data.width);
        const auto height = static_cast<std::size_t>(data.height);
        if (width > std::numeric_limits<std::size_t>::max() / height / 4U || data.pixels.size() != width * height * 4U)
        {
            throw std::invalid_argument("Texture data must contain exactly width * height * 4 RGBA bytes");
        }

        while (nextMemoryTextureId < std::numeric_limits<std::uint64_t>::max())
        {
            const std::string cacheKey = std::string{memoryTexturePrefix} + std::to_string(nextMemoryTextureId++);
            if (textures.find(cacheKey))
            {
                continue;
            }

            ImageData image{data.width, data.height, std::move(data.pixels)};
            auto proxy = std::make_unique<TextureProxy>(std::move(image), renderer, imageLoader);
            return textures.add(cacheKey, std::move(proxy));
        }

        throw std::length_error("AssetManager has exhausted generated texture identifiers");
    }

    AudioClipHandle AssetManager::loadAudioClip(const std::string& path)
    {
        if (audioBackend == nullptr)
        {
            throw std::logic_error("Cannot load audio assets because no audio backend is configured");
        }

        std::string cacheKey;
        const auto resolvedPath = resolvePath(path, cacheKey);
        if (const auto existing = audioClips.find(cacheKey))
        {
            return *existing;
        }

        auto proxy = std::make_unique<AudioClipProxy>(toUtf8Path(resolvedPath), *audioBackend);
        return audioClips.add(cacheKey, std::move(proxy));
    }

    AnimationClipHandle AssetManager::loadAnimationClip(const std::string& path)
    {
        std::string cacheKey;
        const auto resolvedPath = resolvePath(path, cacheKey);
        if (const auto existing = animationClips.find(cacheKey))
        {
            return *existing;
        }

        const Json metadata = readAnimationMetadata(resolvedPath);
        const std::string name = metadata.at("name").get<std::string>();
        const std::string texturePath = metadata.at("texture").get<std::string>();
        const Vector2 frameSize = readVector2(metadata.at("frameSize"), "frameSize", cacheKey);
        const Vector2 cellSize =
            metadata.contains("cellSize") ? readVector2(metadata.at("cellSize"), "cellSize", cacheKey) : frameSize;
        const Vector2 cropOffset = metadata.contains("cropOffset")
                                       ? readVector2(metadata.at("cropOffset"), "cropOffset", cacheKey)
                                       : Vector2{0.0F, 0.0F};
        const int columns = metadata.at("columns").get<int>();
        const std::size_t startFrame = metadata.at("startFrame").get<std::size_t>();
        const std::size_t frameCount = metadata.at("frameCount").get<std::size_t>();
        const float frameDuration = metadata.at("frameDuration").get<float>();
        const bool loop = metadata.at("loop").get<bool>();

        if (name.empty() || !std::isfinite(frameSize.x) || !std::isfinite(frameSize.y) || frameSize.x <= 0.0F ||
            frameSize.y <= 0.0F || !std::isfinite(cellSize.x) || !std::isfinite(cellSize.y) || cellSize.x <= 0.0F ||
            cellSize.y <= 0.0F || !std::isfinite(cropOffset.x) || !std::isfinite(cropOffset.y) || cropOffset.x < 0.0F ||
            cropOffset.y < 0.0F || cropOffset.x > cellSize.x || cropOffset.y > cellSize.y ||
            frameSize.x > cellSize.x - cropOffset.x || frameSize.y > cellSize.y - cropOffset.y || columns <= 0 ||
            frameCount == 0 || !std::isfinite(frameDuration) || frameDuration <= 0.0F)
        {
            throw std::invalid_argument("Animation metadata contains invalid values: " + cacheKey);
        }

        const TextureHandle texture = loadTexture(texturePath);
        SpriteSheet spriteSheet{texture, frameSize, columns, cellSize, cropOffset};
        auto clip =
            std::make_unique<AnimationClip>(name, std::move(spriteSheet), startFrame, frameCount, frameDuration, loop);
        return animationClips.add(cacheKey, std::move(clip));
    }

    TextureProxy& AssetManager::getTexture(TextureHandle handle)
    {
        return textures.get(handle);
    }

    AudioClipProxy& AssetManager::getAudioClip(AudioClipHandle handle)
    {
        return audioClips.get(handle);
    }

    AnimationClip& AssetManager::getAnimationClip(AnimationClipHandle handle)
    {
        return animationClips.get(handle);
    }

    bool AssetManager::isAlive(TextureHandle handle) const noexcept
    {
        return textures.isAlive(handle);
    }

    bool AssetManager::isAlive(AudioClipHandle handle) const noexcept
    {
        return audioClips.isAlive(handle);
    }

    bool AssetManager::isAlive(AnimationClipHandle handle) const noexcept
    {
        return animationClips.isAlive(handle);
    }

    const std::string& AssetManager::getPath(TextureHandle handle) const
    {
        return textures.getPath(handle);
    }

    const std::string& AssetManager::getPath(AudioClipHandle handle) const
    {
        return audioClips.getPath(handle);
    }

    const std::string& AssetManager::getPath(AnimationClipHandle handle) const
    {
        return animationClips.getPath(handle);
    }

    void AssetManager::preloadAll(const PreloadProgress& progress)
    {
        const std::size_t total = textures.size() + audioClips.size();
        std::size_t loaded = 0;
        const auto notifyProgress = [&]
        {
            ++loaded;
            if (progress)
            {
                progress(loaded, total);
            }
        };

        textures.forEach(
            [&](TextureHandle, TextureProxy& proxy)
            {
                proxy.load();
                notifyProgress();
            });
        audioClips.forEach(
            [&](AudioClipHandle, AudioClipProxy& proxy)
            {
                proxy.load();
                notifyProgress();
            });
    }

    void AssetManager::unload(TextureHandle handle)
    {
        textures.get(handle).unload();
    }

    void AssetManager::unload(AudioClipHandle handle)
    {
        audioClips.get(handle).unload();
    }

    void AssetManager::unload(AnimationClipHandle handle)
    {
        if (!animationClips.remove(handle))
        {
            throw std::out_of_range("Cannot unload an invalid or stale animation handle");
        }
    }

    void AssetManager::unloadAll()
    {
        animationClips.clear();
        audioClips.clear();
        textures.clear();
    }

    std::filesystem::path AssetManager::resolvePath(const std::string& path, std::string& cacheKey) const
    {
        if (path.empty() || path.find('\0') != std::string::npos)
        {
            throw std::invalid_argument("Asset path must not be empty or contain null characters");
        }

        const std::filesystem::path inputPath{path};
        if (inputPath.is_absolute() || inputPath.has_root_name() || inputPath.has_root_directory())
        {
            throw std::invalid_argument("Asset paths must be relative to the platform asset root");
        }
        for (const auto& component : inputPath)
        {
            if (component == "..")
            {
                throw std::invalid_argument("Asset paths must not escape the platform asset root");
            }
        }

        const auto normalizedPath = inputPath.lexically_normal();
        if (normalizedPath.empty() || normalizedPath == ".")
        {
            throw std::invalid_argument("Asset path must identify a file");
        }

        cacheKey = normalizedPath.generic_string();
        if (cacheKey.starts_with(memoryTexturePrefix))
        {
            throw std::invalid_argument("Asset path uses a reserved generated-texture prefix");
        }
        return (paths.getAssetRoot() / normalizedPath).lexically_normal();
    }
} // namespace engine::subsystems::assets
