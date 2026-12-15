#include "facades/Physics.h"

#include "core/facades/PhysicsFacadeBinding.h"
#include "runtime/Scene.h"
#include "runtime/SceneManager.h"
#include "subsystems/physics/PhysicsSubsystem.h"

#include <stdexcept>

namespace engine
{
    namespace
    {
        // Alleen zichtbaar in dit bestand. Gezet door de composition root, weer leeg bij het afsluiten.
        subsystems::PhysicsSubsystem* boundPhysics = nullptr;
        SceneManager* boundSceneManager = nullptr;
    } // namespace

    void bindPhysicsFacade(subsystems::PhysicsSubsystem& physics, SceneManager& sceneManager) noexcept
    {
        boundPhysics = &physics;
        boundSceneManager = &sceneManager;
    }

    void unbindPhysicsFacade() noexcept
    {
        boundPhysics = nullptr;
        boundSceneManager = nullptr;
    }

    std::optional<RaycastResult> Physics::raycast(Vector2 origin,
                                                  Vector2 direction,
                                                  float maxDistance,
                                                  std::uint32_t layerMask)
    {
        if (boundPhysics == nullptr || boundSceneManager == nullptr)
            throw std::logic_error("Physics gebruikt terwijl er geen engine is");

        const Scene* scene = boundSceneManager->getActiveScene();
        if (scene == nullptr)
            return std::nullopt;

        return boundPhysics->raycast(origin, direction, maxDistance, layerMask, *scene);
    }
} // namespace engine
