#pragma once

#include "subsystems/physics/IPhysicsWorld.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace engine::subsystems::test
{
    // Test-hulp: een physicswereld die niets simuleert, maar opschrijft hoe hij wordt aangeroepen.
    // Zo is PhysicsSubsystem te testen zonder echte physics-backend.
    //
    // Naspelen in een test:
    // - beweging:  calls.bodies[id].state.position = {5, 3};   (alsof physics de body verplaatst heeft)
    // - botsingen: calls.contactsToReport.push_back(ContactEvent{...});   (pollContacts geeft ze één keer terug)
    // - raycast:   calls.raycastResult = RaycastHit{...};   (raycast geeft dit terug zolang het staat)
    class SpyPhysicsWorld final : public IPhysicsWorld
    {
    public:
        // De test houdt een referentie naar deze gegevens, omdat PhysicsSubsystem de world zelf bezit.
        struct Calls
        {
            struct Body
            {
                BodyDesc desc;                       // waarmee de body gemaakt is
                BodyState state;                     // wat getBodyState teruggeeft; de test mag dit aanpassen
                bool alive{true};                    // false na destroyBody
                bool enabled{true};                  // laatste setBodyEnabled
                std::vector<std::uint32_t> shapeIds; // in volgorde van addShape
                Vector2 totalForce{};                // som van alle applyForce
                Vector2 totalImpulse{};              // som van alle applyImpulse
                int transformSets{0};                // aantal setBodyTransform
                int velocitySets{0};                 // aantal setVelocity
                int angularVelocitySets{0};          // aantal setAngularVelocity
            };

            struct Shape
            {
                std::uint32_t bodyId{BodyHandle::invalidId};
                ShapeDesc desc;
                bool removed{false}; // true na removeShape of destroyBody van de body
            };

            int stepCount{0};
            std::vector<float> stepDeltaTimes;
            Vector2 gravity{};

            std::vector<Body> bodies;  // index = BodyHandle.id
            std::vector<Shape> shapes; // index = ShapeHandle.id
            std::vector<ContactEvent> contactsToReport;

            // Een raycast-aanroep, met precies de argumenten die de world kreeg.
            struct Raycast
            {
                Vector2 origin{};
                Vector2 direction{};
                float maxDistance{0.0F};
                std::uint32_t layerMask{0};
            };
            std::vector<Raycast> raycasts;           // alle raycast-aanroepen, in volgorde
            std::optional<RaycastHit> raycastResult; // wat raycast teruggeeft; de test vult dit in

            // Hoeveel bodies er nog bestaan.
            [[nodiscard]] int aliveBodyCount() const
            {
                int count = 0;
                for (const Body& body : bodies)
                    count += body.alive ? 1 : 0;
                return count;
            }

            // De vormen die nu op deze body zitten (zonder verwijderde).
            [[nodiscard]] std::vector<ShapeDesc> shapesOf(std::uint32_t bodyId) const
            {
                std::vector<ShapeDesc> result;
                for (const Shape& shape : shapes)
                {
                    if (shape.bodyId == bodyId && !shape.removed)
                        result.push_back(shape.desc);
                }
                return result;
            }

            // De laatst gemaakte body die nog bestaat; nullptr als er geen is.
            [[nodiscard]] const Body* lastAliveBody() const
            {
                for (auto body = bodies.rbegin(); body != bodies.rend(); ++body)
                {
                    if (body->alive)
                        return &*body;
                }
                return nullptr;
            }
        };

        explicit SpyPhysicsWorld(Calls& recordedCalls)
            : calls(recordedCalls)
        {
        }

        void step(float deltaTime) override
        {
            ++calls.stepCount;
            calls.stepDeltaTimes.push_back(deltaTime);
        }

        void setGravity(Vector2 gravity) override
        {
            calls.gravity = gravity;
        }

        [[nodiscard]] Vector2 getGravity() const override
        {
            return calls.gravity;
        }

        [[nodiscard]] BodyHandle createBody(const BodyDesc& desc) override
        {
            Calls::Body body;
            body.desc = desc;
            body.state.position = desc.position;
            body.state.rotation = desc.rotation;
            calls.bodies.push_back(body);
            return BodyHandle{.id = static_cast<std::uint32_t>(calls.bodies.size() - 1), .generation = 0};
        }

        void destroyBody(BodyHandle body) override
        {
            if (!isValid(body))
                return;
            calls.bodies[body.id].alive = false;
            for (Calls::Shape& shape : calls.shapes) // net als Box2D: de vormen gaan mee
            {
                if (shape.bodyId == body.id)
                    shape.removed = true;
            }
        }

        [[nodiscard]] bool isValid(BodyHandle body) const override
        {
            return body.generation == 0 && body.id < calls.bodies.size() && calls.bodies[body.id].alive;
        }

        void setBodyEnabled(BodyHandle body, bool enabled) override
        {
            if (isValid(body))
                calls.bodies[body.id].enabled = enabled;
        }

        [[nodiscard]] ShapeHandle addShape(BodyHandle body, const ShapeDesc& shapeDesc) override
        {
            if (!isValid(body))
                return ShapeHandle{};
            calls.shapes.push_back(Calls::Shape{.bodyId = body.id, .desc = shapeDesc});
            const auto shapeId = static_cast<std::uint32_t>(calls.shapes.size() - 1);
            calls.bodies[body.id].shapeIds.push_back(shapeId);
            return ShapeHandle{.id = shapeId, .generation = 0};
        }

        void removeShape(ShapeHandle shape) override
        {
            if (shape.generation == 0 && shape.id < calls.shapes.size())
                calls.shapes[shape.id].removed = true;
        }

        [[nodiscard]] BodyState getBodyState(BodyHandle body) const override
        {
            return isValid(body) ? calls.bodies[body.id].state : BodyState{};
        }

        void setBodyTransform(BodyHandle body, Vector2 position, float rotation) override
        {
            if (!isValid(body))
                return;
            Calls::Body& target = calls.bodies[body.id];
            target.state.position = position;
            target.state.rotation = rotation;
            ++target.transformSets;
        }

        void setVelocity(BodyHandle body, Vector2 velocity) override
        {
            if (!isValid(body))
                return;
            calls.bodies[body.id].state.linearVelocity = velocity;
            ++calls.bodies[body.id].velocitySets;
        }

        void setAngularVelocity(BodyHandle body, float radiansPerSecond) override
        {
            if (!isValid(body))
                return;
            calls.bodies[body.id].state.angularVelocity = radiansPerSecond;
            ++calls.bodies[body.id].angularVelocitySets;
        }

        void applyForce(BodyHandle body, Vector2 force) override
        {
            if (!isValid(body))
                return;
            calls.bodies[body.id].totalForce.x += force.x;
            calls.bodies[body.id].totalForce.y += force.y;
        }

        void applyImpulse(BodyHandle body, Vector2 impulse) override
        {
            if (!isValid(body))
                return;
            calls.bodies[body.id].totalImpulse.x += impulse.x;
            calls.bodies[body.id].totalImpulse.y += impulse.y;
        }

        [[nodiscard]] std::optional<RaycastHit> raycast(Vector2 origin,
                                                        Vector2 direction,
                                                        float maxDistance,
                                                        std::uint32_t layerMask) const override
        {
            calls.raycasts.push_back(Calls::Raycast{
                .origin = origin, .direction = direction, .maxDistance = maxDistance, .layerMask = layerMask});
            return calls.raycastResult;
        }

        [[nodiscard]] std::vector<ContactEvent> pollContacts() override
        {
            return std::exchange(calls.contactsToReport, {});
        }

    private:
        Calls& calls;
    };
} // namespace engine::subsystems::test
