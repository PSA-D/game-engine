#include "PhysicsSubsystem.h"

#include "IPhysicsWorld.h"
#include "NullPhysicsWorld.h"

#include <memory>
#include <utility>

namespace engine::subsystems
{
    PhysicsSubsystem::PhysicsSubsystem(std::unique_ptr<IPhysicsWorld> world, float fixedStep)
        : world(world ? std::move(world) : std::make_unique<NullPhysicsWorld>())
        , timestep(fixedStep, maxAccumulatedTime)
    {
    }

    void PhysicsSubsystem::update(float deltaTime, Scene& scene)
    {
        syncBodies(scene);
        pushToWorld(scene);

        timestep.accumulate(deltaTime);
        while (timestep.shouldStep())
        {
            world->step(timestep.getStep());
            timestep.consumeStep();
        }

        writeBackTransforms(scene);
        dispatchContacts();
    }

    void PhysicsSubsystem::setGravity(Vector2 gravity)
    {
        world->setGravity(gravity);
    }

    Vector2 PhysicsSubsystem::getGravity() const
    {
        return world->getGravity();
    }

    // Leeg tot de Rigidbody/Collider-US.
    void PhysicsSubsystem::syncBodies(Scene& /*scene*/) {}
    void PhysicsSubsystem::pushToWorld(Scene& /*scene*/) {}
    void PhysicsSubsystem::writeBackTransforms(Scene& /*scene*/) {}
    void PhysicsSubsystem::dispatchContacts() {}
} // namespace engine::subsystems
