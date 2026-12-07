#include "facades/Assets.h"

#include "subsystems/assets/AssetManager.h"

namespace engine
{
    Assets::Assets(subsystems::assets::AssetManager& assetManager) noexcept
        : manager(assetManager)
    {
    }

    TextureHandle Assets::loadTexture(const std::string& path)
    {
        return manager.loadTexture(path);
    }

    AudioClipHandle Assets::loadAudioClip(const std::string& path)
    {
        return manager.loadAudioClip(path);
    }

    AnimationClipHandle Assets::loadAnimationClip(const std::string& path)
    {
        return manager.loadAnimationClip(path);
    }

    bool Assets::isAlive(TextureHandle handle) const noexcept
    {
        return manager.isAlive(handle);
    }

    bool Assets::isAlive(AudioClipHandle handle) const noexcept
    {
        return manager.isAlive(handle);
    }

    bool Assets::isAlive(AnimationClipHandle handle) const noexcept
    {
        return manager.isAlive(handle);
    }

    const std::string& Assets::getPath(TextureHandle handle) const
    {
        return manager.getPath(handle);
    }

    const std::string& Assets::getPath(AudioClipHandle handle) const
    {
        return manager.getPath(handle);
    }

    const std::string& Assets::getPath(AnimationClipHandle handle) const
    {
        return manager.getPath(handle);
    }

    void Assets::preloadAll(const PreloadProgress& progress)
    {
        manager.preloadAll(progress);
    }

    void Assets::unload(TextureHandle handle)
    {
        manager.unload(handle);
    }

    void Assets::unload(AudioClipHandle handle)
    {
        manager.unload(handle);
    }

    void Assets::unload(AnimationClipHandle handle)
    {
        manager.unload(handle);
    }

    void Assets::unloadAll()
    {
        manager.unloadAll();
    }
} // namespace engine
