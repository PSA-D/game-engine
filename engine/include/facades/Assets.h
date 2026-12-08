#pragma once

#include "runtime/AssetHandles.h"

#include <cstddef>
#include <functional>
#include <string>

namespace engine
{
    class Assets
    {
    public:
        using PreloadProgress = std::function<void(std::size_t loaded, std::size_t total)>;

        Assets() = delete;

        [[nodiscard]] static TextureHandle loadTexture(const std::string& path);
        [[nodiscard]] static AudioClipHandle loadAudioClip(const std::string& path);
        [[nodiscard]] static AnimationClipHandle loadAnimationClip(const std::string& path);

        [[nodiscard]] static bool isAlive(TextureHandle handle) noexcept;
        [[nodiscard]] static bool isAlive(AudioClipHandle handle) noexcept;
        [[nodiscard]] static bool isAlive(AnimationClipHandle handle) noexcept;
        [[nodiscard]] static const std::string& getPath(TextureHandle handle);
        [[nodiscard]] static const std::string& getPath(AudioClipHandle handle);
        [[nodiscard]] static const std::string& getPath(AnimationClipHandle handle);

        static void preloadAll(const PreloadProgress& progress = {});
        static void unload(TextureHandle handle);
        static void unload(AudioClipHandle handle);
        static void unload(AnimationClipHandle handle);
        static void unloadAll();
    };
} // namespace engine
