#include "facades/AssetsFacade.h"

#include "core/facades/AssetsFacadeBinding.h"
#include "subsystems/assets/AnimationClip.h"
#include "subsystems/assets/AssetManager.h"
#include "subsystems/assets/AudioClipProxy.h"
#include "subsystems/assets/TextureProxy.h"

#include <stdexcept>
#include <utility>

namespace engine
{
    namespace
    {
        subsystems::assets::AssetManager* boundAssets = nullptr;

        auto assets() -> subsystems::assets::AssetManager&
        {
            if (boundAssets == nullptr)
            {
                throw std::logic_error("AssetsFacade gebruikt terwijl er geen engine is");
            }
            return *boundAssets;
        }
    } // namespace

    void bindAssetsFacade(subsystems::assets::AssetManager& assetManager) noexcept
    {
        boundAssets = &assetManager;
    }

    void unbindAssetsFacade() noexcept
    {
        boundAssets = nullptr;
    }

    TextureHandle AssetsFacade::loadTexture(const std::string& path)
    {
        return assets().loadTexture(path);
    }

    TextureHandle AssetsFacade::createTexture(TextureData data)
    {
        return assets().createTexture(std::move(data));
    }

    platform::ITexture& getTextureForRendering(TextureHandle handle)
    {
        return assets().getTexture(handle).getReal();
    }

    AudioClipHandle AssetsFacade::loadAudioClip(const std::string& path)
    {
        return assets().loadAudioClip(path);
    }

    float AssetsFacade::getAudioDuration(AudioClipHandle handle)
    {
        return assets().getAudioClip(handle).getDuration();
    }

    AnimationClipHandle AssetsFacade::loadAnimationClip(const std::string& path)
    {
        return assets().loadAnimationClip(path);
    }

    Rect AssetsFacade::getAnimationFrameRect(AnimationClipHandle handle, float elapsedSeconds)
    {
        auto& clip = assets().getAnimationClip(handle);
        return clip.getFrameRect(clip.getFrame(elapsedSeconds));
    }

    TextureHandle AssetsFacade::getAnimationTextureHandle(AnimationClipHandle handle)
    {
        return assets().getAnimationClip(handle).getTexture();
    }

    bool AssetsFacade::isAlive(TextureHandle handle)
    {
        return assets().isAlive(handle);
    }

    bool AssetsFacade::isAlive(AudioClipHandle handle)
    {
        return assets().isAlive(handle);
    }

    bool AssetsFacade::isAlive(AnimationClipHandle handle)
    {
        return assets().isAlive(handle);
    }

    const std::string& AssetsFacade::getPath(TextureHandle handle)
    {
        return assets().getPath(handle);
    }

    const std::string& AssetsFacade::getPath(AudioClipHandle handle)
    {
        return assets().getPath(handle);
    }

    const std::string& AssetsFacade::getPath(AnimationClipHandle handle)
    {
        return assets().getPath(handle);
    }

    void AssetsFacade::preloadAll(const PreloadProgress& progress)
    {
        assets().preloadAll(progress);
    }

    void AssetsFacade::unload(TextureHandle handle)
    {
        assets().unload(handle);
    }

    void AssetsFacade::unload(AudioClipHandle handle)
    {
        assets().unload(handle);
    }

    void AssetsFacade::unload(AnimationClipHandle handle)
    {
        assets().unload(handle);
    }

    void AssetsFacade::unloadAll()
    {
        assets().unloadAll();
    }
} // namespace engine
