#pragma once

namespace engine::subsystems::assets
{
    class AssetManager;
} // namespace engine::subsystems::assets

namespace engine
{
    void bindAssetsFacade(subsystems::assets::AssetManager& assets) noexcept;
    void unbindAssetsFacade() noexcept;
} // namespace engine
