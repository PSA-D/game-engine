#pragma once

namespace engine
{
    class SceneManager;
} // namespace engine

namespace engine::subsystems
{
    class PhysicsSubsystem;
} // namespace engine::subsystems

namespace engine
{
    // Koppelt de Physics-facade aan de engine. Alleen de composition root (EngineImpl) roept dit aan.
    // De raycast zoekt in de actieve scene van sceneManager.
    void bindPhysicsFacade(subsystems::PhysicsSubsystem& physics, SceneManager& sceneManager) noexcept;
    void unbindPhysicsFacade() noexcept;
} // namespace engine
