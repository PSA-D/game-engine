#pragma once

namespace engine::subsystems::assets
{
    class AssetManager;
} // namespace engine::subsystems::assets

namespace engine::detail
{
    // EngineImpl can bind its owned manager here once the platform services are ready.
    void bindAssetsManager(subsystems::assets::AssetManager* manager) noexcept;
} // namespace engine::detail
