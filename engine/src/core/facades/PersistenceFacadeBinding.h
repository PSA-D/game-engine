#pragma once

namespace engine::subsystems
{
    class PersistenceSubsystem;
}

namespace engine
{
    void bindPersistenceFacade(subsystems::PersistenceSubsystem& persistence) noexcept;
    void unbindPersistenceFacade() noexcept;
} // namespace engine
