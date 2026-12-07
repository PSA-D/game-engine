#pragma once

#include "FixedTimestep.h"
#include "IPhysicsWorld.h"
#include "utils/Vector2.h"

#include <memory>

namespace engine
{
    class Scene;
} // namespace engine

namespace engine::subsystems
{
    // Beheert de physics: bezit de physicswereld en laat die met een vaste tijdstap steppen.
    // Zonder backend (world == nullptr) valt hij terug op een NullPhysicsWorld.
    class PhysicsSubsystem
    {
    public:
        static constexpr float maxAccumulatedTime{0.25F};

        PhysicsSubsystem(std::unique_ptr<IPhysicsWorld> world, float fixedStep);

        void update(float deltaTime, Scene& scene);
        void setGravity(Vector2 gravity);
        [[nodiscard]] Vector2 getGravity() const;

    private:
        void syncBodies(Scene& scene);          // leeg tot de Rigidbody/Collider-US
        void pushToWorld(Scene& scene);         // leeg tot de Rigidbody/Collider-US
        void writeBackTransforms(Scene& scene); // leeg tot de Rigidbody/Collider-US
        void dispatchContacts();                // leeg tot de Rigidbody/Collider-US

        std::unique_ptr<IPhysicsWorld> world;
        FixedTimestep timestep;
    };
} // namespace engine::subsystems
