#pragma once

#include "runtime/AssetHandles.h"
#include "runtime/TextureData.h"
#include "subsystems/assets/AssetCache.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>

namespace engine::platform
{
    class IAudioBackend;
    class IImageLoader;
    class IPlatformPaths;
    class IRenderer;
} // namespace engine::platform

namespace engine::subsystems::assets
{
    class AnimationClip;
    class AudioClipProxy;
    class TextureProxy;

    class AssetManager
    {
    public:
        using PreloadProgress = std::function<void(std::size_t loaded, std::size_t total)>;

        AssetManager(platform::IRenderer& renderer,
                     platform::IImageLoader& imageLoader,
                     platform::IAudioBackend& audioBackend,
                     const platform::IPlatformPaths& paths);
        AssetManager(platform::IRenderer& renderer,
                     platform::IImageLoader& imageLoader,
                     const platform::IPlatformPaths& paths);
        ~AssetManager();
        AssetManager(const AssetManager&) = delete;
        auto operator=(const AssetManager&) -> AssetManager& = delete;
        AssetManager(AssetManager&&) = delete;
        auto operator=(AssetManager&&) -> AssetManager& = delete;

        [[nodiscard]] TextureHandle loadTexture(const std::string& path);
        [[nodiscard]] TextureHandle createTexture(TextureData data);
        [[nodiscard]] AudioClipHandle loadAudioClip(const std::string& path);
        [[nodiscard]] AnimationClipHandle loadAnimationClip(const std::string& path);

        [[nodiscard]] TextureProxy& getTexture(TextureHandle handle);
        [[nodiscard]] AudioClipProxy& getAudioClip(AudioClipHandle handle);
        [[nodiscard]] AnimationClip& getAnimationClip(AnimationClipHandle handle);

        [[nodiscard]] bool isAlive(TextureHandle handle) const noexcept;
        [[nodiscard]] bool isAlive(AudioClipHandle handle) const noexcept;
        [[nodiscard]] bool isAlive(AnimationClipHandle handle) const noexcept;
        [[nodiscard]] const std::string& getPath(TextureHandle handle) const;
        [[nodiscard]] const std::string& getPath(AudioClipHandle handle) const;
        [[nodiscard]] const std::string& getPath(AnimationClipHandle handle) const;

        void preloadAll(const PreloadProgress& progress = {});
        void unload(TextureHandle handle);
        void unload(AudioClipHandle handle);
        void unload(AnimationClipHandle handle);
        void unloadAll();

    private:
        [[nodiscard]] std::filesystem::path resolvePath(const std::string& path, std::string& cacheKey) const;

        platform::IRenderer& renderer;
        platform::IImageLoader& imageLoader;
        platform::IAudioBackend* audioBackend;
        const platform::IPlatformPaths& paths;
        AssetCache<TextureProxy> textures;
        AssetCache<AudioClipProxy> audioClips;
        AssetCache<AnimationClip> animationClips;
        std::uint64_t nextMemoryTextureId{0};
    };
} // namespace engine::subsystems::assets
