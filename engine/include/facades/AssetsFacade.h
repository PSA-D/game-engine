#pragma once

#include "runtime/AssetHandles.h"
#include "runtime/TextureData.h"
#include "utils/Rect.h"

#include <cstddef>
#include <functional>
#include <string>

namespace engine
{
    class AssetsFacade
    {
    public:
        using PreloadProgress = std::function<void(std::size_t loaded, std::size_t total)>;

        AssetsFacade() = delete;

        [[nodiscard]] static TextureHandle loadTexture(const std::string& path);
        [[nodiscard]] static TextureHandle createTexture(TextureData data);
        [[nodiscard]] static AudioClipHandle loadAudioClip(const std::string& path);
        [[nodiscard]] static float getAudioDuration(AudioClipHandle handle);
        [[nodiscard]] static AnimationClipHandle loadAnimationClip(const std::string& path);
        [[nodiscard]] static Rect getAnimationFrameRect(AnimationClipHandle handle, float elapsedSeconds);
        [[nodiscard]] static TextureHandle getAnimationTextureHandle(AnimationClipHandle handle);

        [[nodiscard]] static bool isAlive(TextureHandle handle);
        [[nodiscard]] static bool isAlive(AudioClipHandle handle);
        [[nodiscard]] static bool isAlive(AnimationClipHandle handle);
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
