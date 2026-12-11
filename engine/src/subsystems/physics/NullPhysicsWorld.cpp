#include "NullPhysicsWorld.h"

namespace engine::subsystems
{
    BodyHandle NullPhysicsWorld::createBody(const BodyDesc& desc)
    {
        const auto id = static_cast<std::uint32_t>(states.size());
        states.push_back(BodyState{.position = desc.position, .rotation = desc.rotation});
        generations.push_back(0);
        return BodyHandle{.id = id, .generation = 0};
    }

    bool NullPhysicsWorld::isValid(BodyHandle body) const
    {
        return body.id < generations.size() && generations[body.id] == body.generation;
    }

    void NullPhysicsWorld::destroyBody(BodyHandle body)
    {
        if (isValid(body))
            ++generations[body.id];
    }

    BodyState NullPhysicsWorld::getBodyState(BodyHandle body) const
    {
        return isValid(body) ? states[body.id] : BodyState{};
    }

    void NullPhysicsWorld::setBodyTransform(BodyHandle body, Vector2 position, float rotation)
    {
        if (!isValid(body))
            return;
        states[body.id].position = position;
        states[body.id].rotation = rotation;
    }

    void NullPhysicsWorld::setVelocity(BodyHandle body, Vector2 velocity)
    {
        if (isValid(body))
            states[body.id].linearVelocity = velocity;
    }

    void NullPhysicsWorld::setAngularVelocity(BodyHandle body, float radiansPerSecond)
    {
        if (isValid(body))
            states[body.id].angularVelocity = radiansPerSecond;
    }

    ShapeHandle NullPhysicsWorld::addShape(BodyHandle body, const ShapeDesc& /*desc*/)
    {
        if (!isValid(body))
            return ShapeHandle{};
        return ShapeHandle{.id = nextShapeId++, .generation = 0};
    }
} // namespace engine::subsystems
