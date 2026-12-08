#include "facades/Assets.h"

#include "facades/AssetsBinding.h"
#include "subsystems/assets/AssetManager.h"

#include <stdexcept>

namespace engine
{
    namespace
    {
        subsystems::assets::AssetManager* boundManager{nullptr};

        auto getBoundManager() -> subsystems::assets::AssetManager&
        {
            if (boundManager == nullptr)
            {
                throw std::logic_error("Assets facade is not bound to an engine");
            }
            return *boundManager;
        }
    } // namespace

    namespace detail
    {
        void bindAssetsManager(subsystems::assets::AssetManager* manager) noexcept
        {
            boundManager = manager;
        }
    } // namespace detail

    TextureHandle Assets::loadTexture(const std::string& path)
    {
        return getBoundManager().loadTexture(path);
    }

    AudioClipHandle Assets::loadAudioClip(const std::string& path)
    {
        return getBoundManager().loadAudioClip(path);
    }

    AnimationClipHandle Assets::loadAnimationClip(const std::string& path)
    {
        return getBoundManager().loadAnimationClip(path);
    }

    bool Assets::isAlive(TextureHandle handle) noexcept
    {
        return boundManager != nullptr && boundManager->isAlive(handle);
    }

    bool Assets::isAlive(AudioClipHandle handle) noexcept
    {
        return boundManager != nullptr && boundManager->isAlive(handle);
    }

    bool Assets::isAlive(AnimationClipHandle handle) noexcept
    {
        return boundManager != nullptr && boundManager->isAlive(handle);
    }

    const std::string& Assets::getPath(TextureHandle handle)
    {
        return getBoundManager().getPath(handle);
    }

    const std::string& Assets::getPath(AudioClipHandle handle)
    {
        return getBoundManager().getPath(handle);
    }

    const std::string& Assets::getPath(AnimationClipHandle handle)
    {
        return getBoundManager().getPath(handle);
    }

    void Assets::preloadAll(const PreloadProgress& progress)
    {
        getBoundManager().preloadAll(progress);
    }

    void Assets::unload(TextureHandle handle)
    {
        getBoundManager().unload(handle);
    }

    void Assets::unload(AudioClipHandle handle)
    {
        getBoundManager().unload(handle);
    }

    void Assets::unload(AnimationClipHandle handle)
    {
        getBoundManager().unload(handle);
    }

    void Assets::unloadAll()
    {
        getBoundManager().unloadAll();
    }
} // namespace engine
