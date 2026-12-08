#pragma once

#include "runtime/AssetHandles.h"

namespace engine::subsystems::assets
{
    class AssetManager;
} // namespace engine::subsystems::assets

namespace engine::platform
{
    class ITexture;
} // namespace engine::platform

namespace engine
{
    void bindAssetsFacade(subsystems::assets::AssetManager& assets) noexcept;
    void unbindAssetsFacade() noexcept;
    [[nodiscard]] platform::ITexture& getTextureForRendering(TextureHandle handle);
} // namespace engine
