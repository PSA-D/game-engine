#pragma once

#include "platform/IAudioBackend.h"
#include "platform/IPlatformPaths.h"
#include "platform/IRenderer.h"
#include "runtime/AssetHandles.h"
#include "subsystems/assets/AnimationClip.h"
#include "subsystems/assets/AssetCache.h"
#include "subsystems/assets/AudioClipProxy.h"
#include "subsystems/assets/TextureProxy.h"

#include <cstddef>
#include <filesystem>
#include <functional>
#include <string>

namespace engine::subsystems::assets
{
    class AssetManager
    {
    public:
        using PreloadProgress = std::function<void(std::size_t loaded, std::size_t total)>;

        AssetManager(platform::IRenderer& renderer,
                     platform::IAudioBackend& audioBackend,
                     const platform::IPlatformPaths& paths);
        AssetManager(const AssetManager&) = delete;
        auto operator=(const AssetManager&) -> AssetManager& = delete;
        AssetManager(AssetManager&&) = delete;
        auto operator=(AssetManager&&) -> AssetManager& = delete;

        [[nodiscard]] TextureHandle loadTexture(const std::string& path);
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
        platform::IAudioBackend& audioBackend;
        const platform::IPlatformPaths& paths;
        AssetCache<TextureProxy> textures;
        AssetCache<AudioClipProxy> audioClips;
        AssetCache<AnimationClip> animationClips;
    };
} // namespace engine::subsystems::assets
