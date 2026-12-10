#pragma once

namespace engine::subsystems
{
    namespace assets
    {
        class AssetManager;
    } // namespace assets
} // namespace engine::subsystems

namespace engine
{
    void bindAssetsFacade(subsystems::assets::AssetManager& assets) noexcept;
    void unbindAssetsFacade() noexcept;
} // namespace engine
