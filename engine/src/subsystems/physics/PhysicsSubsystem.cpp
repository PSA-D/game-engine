#include "PhysicsSubsystem.h"

#include "IPhysicsWorld.h"
#include "NullPhysicsWorld.h"
#include "ShapeConversion.h"
#include "runtime/BehaviourScript.h"
#include "runtime/Collider.h"
#include "runtime/Collision.h"
#include "runtime/GameObject.h"
#include "runtime/Rigidbody.h"
#include "runtime/Scene.h"
#include "runtime/Transform.h"

#include <algorithm>
#include <memory>
#include <ranges>
#include <utility>

namespace engine::subsystems
{
    namespace
    {
        template <typename T>
        bool isAttached(GameObject& owner, const T* component)
        {
            const auto all = owner.getComponents<T>();
            return std::find(all.begin(), all.end(), component) != all.end();
        }
    } // namespace

    PhysicsSubsystem::PhysicsSubsystem(std::unique_ptr<IPhysicsWorld> world, float fixedStep)
        : world(world ? std::move(world) : std::make_unique<NullPhysicsWorld>())
        , timestep(fixedStep, maxAccumulatedTime)
    {
    }

    void PhysicsSubsystem::update(float deltaTime, Scene& scene)
    {
        syncBodies(scene);
        // Dezelfde grens als FixedTimestep: tijd boven maxAccumulatedTime wordt ook niet gesimuleerd.
        pushToWorld(std::clamp(deltaTime, 0.0F, maxAccumulatedTime));

        timestep.accumulate(deltaTime);
        while (timestep.shouldStep())
        {
            world->step(timestep.getStep());
            timestep.consumeStep();
        }

        writeBackTransforms();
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

    std::optional<RaycastResult> PhysicsSubsystem::raycast(
        Vector2 origin, Vector2 direction, float maxDistance, std::uint32_t layerMask, const Scene& scene) const
    {
        const std::optional<RaycastHit> hit = world->raycast(origin, direction, maxDistance, layerMask);
        if (!hit.has_value())
            return std::nullopt;

        const ShapeEntry* shape = findShape(hit->shape);
        if (shape == nullptr)
            return std::nullopt;

        // De pointers in ShapeEntry zijn van de laatste update. Eerst controleren of ze nog bestaan,
        // pas daarna gebruiken (een verwijderde collider of vernietigd object wordt niet teruggegeven).
        GameObject* gameObject = scene.findGameObject(shape->objectId);
        if (gameObject == nullptr || !isAttached(*gameObject, shape->collider) || !shape->collider->isEnabled())
            return std::nullopt;

        return RaycastResult{.gameObject = gameObject,
                             .collider = shape->collider,
                             .point = hit->point,
                             .normal = hit->normal,
                             .distance = hit->distance};
    }

    void PhysicsSubsystem::syncBodies(Scene& scene)
    {
        for (auto& entry : bodyByObject | std::views::values)
            entry.seen = false;

        for (GameObject* gameObject : collectPhysicsObjects(scene))
        {
            Signature wanted = makeSignature(*gameObject);
            auto found = bodyByObject.find(gameObject->getId());

            if (found == bodyByObject.end())
            {
                found = bodyByObject.emplace(gameObject->getId(), createBodyFor(*gameObject, std::move(wanted))).first;
            }
            else if (found->second.signature != wanted)
            {
                const BodyState oldState = world->getBodyState(found->second.handle);
                destroyEntry(found->second);
                found->second = createBodyFor(*gameObject, std::move(wanted));
                // B5: de nieuwe body beweegt en draait door zoals de oude
                world->setVelocity(found->second.handle, oldState.linearVelocity);
                world->setAngularVelocity(found->second.handle, oldState.angularVelocity);
            }

            BodyEntry& entry = found->second;
            entry.gameObject = gameObject;
            entry.rigidbody = gameObject->getComponent<Rigidbody>();
            entry.seen = true;

            const bool enabled = entry.rigidbody == nullptr || entry.rigidbody->isEnabled();
            if (enabled != entry.rigidbodyEnabled)
            {
                world->setBodyEnabled(entry.handle, enabled); // B6
                entry.rigidbodyEnabled = enabled;
            }
        }

        std::erase_if(bodyByObject,
                      [this](auto& item)
                      {
                          if (item.second.seen)
                              return false;
                          destroyEntry(item.second);
                          return true;
                      });
    }

    void PhysicsSubsystem::pushToWorld(float frameTime)
    {
        for (auto& entry : bodyByObject | std::views::values)
        {
            // Heeft de game de Transform veranderd sinds de vorige write-back? Dan de body erheen zetten.
            const Transform& transform = entry.gameObject->getTransform();
            const Vector2 position = transform.getWorldPosition();
            const float rotation = transform.getWorldRotation();
            if (position != entry.lastPosition || rotation != entry.lastRotation)
            {
                world->setBodyTransform(entry.handle, position, rotation);
                entry.lastPosition = position;
                entry.lastRotation = rotation;
            }

            if (entry.rigidbody == nullptr)
                continue;
            const RigidbodyCommands commands = entry.rigidbody->takePendingCommands();
            if (!entry.rigidbody->isEnabled())
                continue;
            if (commands.velocity.has_value())
                world->setVelocity(entry.handle, *commands.velocity);
            // B9: een kracht werkt de hele frame. De backend wist krachten na elke step, en een frame heeft
            // 0, 1 of meer steps. Daarom geven we de kracht als impuls (kracht × frametijd) door: dan is het
            // effect gelijk, hoeveel steps er ook komen.
            const Vector2 impulse{commands.impulse.x + (commands.force.x * frameTime),
                                  commands.impulse.y + (commands.force.y * frameTime)};
            if (impulse != Vector2{})
                world->applyImpulse(entry.handle, impulse);
        }
    }

    void PhysicsSubsystem::writeBackTransforms()
    {
        for (auto& entry : bodyByObject | std::views::values)
        {
            Rigidbody* rigidbody = entry.rigidbody;
            if (rigidbody == nullptr || !rigidbody->isEnabled() || rigidbody->getBodyType() == BodyType::Static)
                continue;

            const BodyState state = world->getBodyState(entry.handle);
            Transform& transform = entry.gameObject->getTransform();
            transform.setWorldPosition(state.position);
            transform.setWorldRotation(state.rotation);
            rigidbody->syncVelocity(state.linearVelocity);

            entry.lastPosition = transform.getWorldPosition();
            entry.lastRotation = transform.getWorldRotation();
        }
    }

    void PhysicsSubsystem::dispatchContacts()
    {
        for (const ContactEvent& event : world->pollContacts())
        {
            const ShapeEntry* shapeA = findShape(event.shapeA);
            const ShapeEntry* shapeB = findShape(event.shapeB);
            if (shapeA == nullptr || shapeB == nullptr)
                continue;

            notify(*shapeA, *shapeB, event);
            notify(*shapeB, *shapeA, event);
        }
    }

    std::vector<GameObject*> PhysicsSubsystem::collectPhysicsObjects(Scene& scene)
    {
        std::vector<GameObject*> objects;
        const auto add = [&objects](GameObject& gameObject)
        {
            if (std::ranges::find(objects, &gameObject) == objects.end())
                objects.push_back(&gameObject);
        };

        for (Rigidbody* rigidbody : scene.findComponents<Rigidbody>())
            add(rigidbody->getOwner());
        for (Collider* collider : scene.findComponents<Collider>())
        {
            if (collider->isEnabled())
                add(collider->getOwner());
        }
        return objects;
    }

    PhysicsSubsystem::Signature PhysicsSubsystem::makeSignature(GameObject& gameObject)
    {
        Signature signature;
        if (const Rigidbody* rigidbody = gameObject.getComponent<Rigidbody>())
        {
            signature.rigidbody = rigidbody;
            signature.rigidbodyRevision = rigidbody->getRevision();
        }
        for (const Collider* collider : gameObject.getComponents<Collider>())
        {
            if (collider->isEnabled())
                signature.colliders.emplace_back(collider, collider->getRevision());
        }
        return signature;
    }

    PhysicsSubsystem::BodyEntry PhysicsSubsystem::createBodyFor(GameObject& gameObject, Signature signature)
    {
        const Transform& transform = gameObject.getTransform();

        // 1. De body: zonder Rigidbody is hij static (muur, vloer).
        BodyDesc bodyDesc;
        bodyDesc.position = transform.getWorldPosition();
        bodyDesc.rotation = transform.getWorldRotation();
        bodyDesc.type = BodyType::Static;

        const Rigidbody* rigidbody = gameObject.getComponent<Rigidbody>();
        if (rigidbody != nullptr)
        {
            bodyDesc.type = rigidbody->getBodyType();
            bodyDesc.gravityScale = rigidbody->getGravityScale();
            bodyDesc.linearDamping = rigidbody->getLinearDamping();
            bodyDesc.angularDamping = rigidbody->getAngularDamping();
            bodyDesc.fixedRotation = rigidbody->isFixedRotation();
        }

        // 2. De vormen, met de massa verdeeld over de vormen (B2).
        std::vector<Collider*> colliders;
        std::vector<ShapeDesc> shapeDescs;
        for (Collider* collider : gameObject.getComponents<Collider>())
        {
            if (!collider->isEnabled())
                continue;
            colliders.push_back(collider);
            shapeDescs.push_back(toShapeDesc(*collider));
        }
        if (rigidbody != nullptr && rigidbody->getBodyType() == BodyType::Dynamic)
            applyMass(shapeDescs, rigidbody->getMass());

        // 3. In de world zetten en onthouden welke shape bij welke collider hoort.
        BodyEntry entry;
        entry.handle = world->createBody(bodyDesc);
        entry.signature = std::move(signature);
        entry.lastPosition = bodyDesc.position;
        entry.lastRotation = bodyDesc.rotation;

        for (std::size_t i = 0; i < colliders.size(); ++i)
        {
            const ShapeHandle shape = world->addShape(entry.handle, shapeDescs[i]);
            entry.shapes.push_back(shape);
            colliderByShape[shape.id] = ShapeEntry{shape, colliders[i], gameObject.getId()};
        }
        return entry;
    }

    void PhysicsSubsystem::destroyEntry(BodyEntry& entry)
    {
        for (const ShapeHandle& shape : entry.shapes)
        {
            const auto found = colliderByShape.find(shape.id);
            if (found != colliderByShape.end() && found->second.handle == shape)
                colliderByShape.erase(found);
        }
        entry.shapes.clear();
        world->destroyBody(entry.handle);
    }

    const PhysicsSubsystem::ShapeEntry* PhysicsSubsystem::findShape(ShapeHandle handle) const
    {
        const auto found = colliderByShape.find(handle.id);
        return found != colliderByShape.end() && found->second.handle == handle ? &found->second : nullptr;
    }

    void PhysicsSubsystem::notify(const ShapeEntry& self, const ShapeEntry& other, const ContactEvent& event)
    {
        const auto selfEntry = bodyByObject.find(self.objectId);
        const auto otherEntry = bodyByObject.find(other.objectId);
        if (selfEntry == bodyByObject.end() || otherEntry == bodyByObject.end())
            return;
        GameObject& selfObject = *selfEntry->second.gameObject;
        GameObject& otherObject = *otherEntry->second.gameObject;

        const bool begin = event.kind == ContactKind::Begin;
        for (BehaviourScript* script : selfObject.getComponents<BehaviourScript>())
        {
            if (!isAttached(selfObject, self.collider) || !isAttached(otherObject, other.collider))
                return;
            if (!isAttached(selfObject, script))
                continue;

            if (event.isTrigger)
            {
                if (begin)
                    script->notifyTriggerEnter(*other.collider);
                else
                    script->notifyTriggerExit(*other.collider);
            }
            else
            {
                const Collision collision{.other = &otherObject, .otherCollider = other.collider};
                if (begin)
                    script->notifyCollisionEnter(collision);
                else
                    script->notifyCollisionExit(collision);
            }
        }
    }
} // namespace engine::subsystems
