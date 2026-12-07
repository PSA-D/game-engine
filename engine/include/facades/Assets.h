#pragma once

#include "runtime/AssetHandles.h"

#include <cstddef>
#include <functional>
#include <string>

namespace engine::subsystems::assets
{
    class AssetManager;
} // namespace engine::subsystems::assets

namespace engine
{
    class Assets
    {
    public:
        using PreloadProgress = std::function<void(std::size_t loaded, std::size_t total)>;

        explicit Assets(subsystems::assets::AssetManager& manager) noexcept;

        [[nodiscard]] TextureHandle loadTexture(const std::string& path);
        [[nodiscard]] AudioClipHandle loadAudioClip(const std::string& path);
        [[nodiscard]] AnimationClipHandle loadAnimationClip(const std::string& path);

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
        subsystems::assets::AssetManager& manager;
    };
} // namespace engine
