#include "backends/box2d/Box2DPhysicsWorld.h"

#include "backends/box2d/Box2DConvert.h"

#include <array>
#include <box2d/box2d.h>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <stdexcept>
#include <utility>

namespace engine::backends
{
    using subsystems::BodyDesc;
    using subsystems::BodyHandle;
    using subsystems::ContactEvent;
    using subsystems::ContactKind;
    using subsystems::ShapeDesc;
    using subsystems::ShapeHandle;
    using subsystems::ShapeType;

    namespace
    {
        constexpr std::size_t minPolygonVertices{3};
        constexpr float half{0.5F};

        bool isFinite(Vector2 vector) noexcept
        {
            return std::isfinite(vector.x) && std::isfinite(vector.y);
        }

        bool isPositive(float value) noexcept
        {
            return value > 0.0F && std::isfinite(value);
        }

        bool isValidBodyDesc(const BodyDesc& desc) noexcept
        {
            return isFinite(desc.position) && std::isfinite(desc.rotation) && std::isfinite(desc.gravityScale) &&
                   desc.linearDamping >= 0.0F && std::isfinite(desc.linearDamping) && desc.angularDamping >= 0.0F &&
                   std::isfinite(desc.angularDamping);
        }

        bool isValidMaterial(const ShapeDesc& desc) noexcept
        {
            return desc.density >= 0.0F && std::isfinite(desc.density) && desc.friction >= 0.0F &&
                   std::isfinite(desc.friction) && desc.bounciness >= 0.0F && desc.bounciness <= 1.0F;
        }

        // Box2D 3.1 heeft b2BodyDef::fixedRotation, Box2D 3.2 vervangt dat door motionLocks.
        // Lokaal kan vcpkg een andere versie installeren dan in de CI, dus dit werkt met allebei:
        // de tak die niet bij de versie past, wordt niet gecompileerd (Def is een template-parameter).
        template <typename Def>
        void setFixedRotation(Def& def, bool fixedRotation) noexcept
        {
            if constexpr (requires { def.motionLocks; })
                def.motionLocks.angularZ = fixedRotation;
            else
                def.fixedRotation = fixedRotation;
        }

        b2BodyDef makeBodyDef(const BodyDesc& desc) noexcept
        {
            b2BodyDef def = b2DefaultBodyDef();
            def.type = Box2DConvert::toB2BodyType(desc.type);
            def.position = Box2DConvert::toB2Vec(desc.position);
            def.rotation = Box2DConvert::toB2Rot(desc.rotation);
            def.gravityScale = desc.gravityScale;
            def.linearDamping = desc.linearDamping;
            def.angularDamping = desc.angularDamping;
            setFixedRotation(def, desc.fixedRotation); // de body mag niet draaien
            return def;
        }

        b2ShapeDef makeShapeDef(const ShapeDesc& desc) noexcept
        {
            b2ShapeDef def = b2DefaultShapeDef();
            def.density = desc.density;
            def.material.friction = desc.friction;
            def.material.restitution = desc.bounciness;
            def.isSensor = desc.isTrigger;
            // Box2D meldt standaard geen botsingen: zonder deze vlaggen komen er nooit callbacks.
            def.enableSensorEvents = true;             // anders ziet een trigger deze shape niet
            def.enableContactEvents = !desc.isTrigger; // een trigger meldt zich via sensor-events
            def.filter = Box2DConvert::toB2Filter(desc.layer, desc.collidesWith);
            return def;
        }

        // Box of Polygon als Box2D-polygoon, verschoven met de offset. std::nullopt als de vorm ongeldig is;
        // Box2D zelf zou daar een assert op geven.
        std::optional<b2Polygon> makePolygon(const ShapeDesc& desc)
        {
            if (!isFinite(desc.offset))
                return std::nullopt;

            if (desc.type == ShapeType::Box)
            {
                if (!isPositive(desc.size.x) || !isPositive(desc.size.y))
                    return std::nullopt;
                // De engine geeft de hele breedte/hoogte, Box2D wil de helft.
                return b2MakeOffsetBox(
                    desc.size.x * half, desc.size.y * half, Box2DConvert::toB2Vec(desc.offset), b2Rot_identity);
            }

            const std::size_t count = desc.vertices.size();
            if (count < minPolygonVertices || count > B2_MAX_POLYGON_VERTICES)
                return std::nullopt;

            std::array<b2Vec2, B2_MAX_POLYGON_VERTICES> points{};
            for (std::size_t i = 0; i < count; ++i)
            {
                const Vector2& vertex = desc.vertices[i];
                if (!isFinite(vertex))
                    return std::nullopt;
                points.at(i) = b2Vec2{vertex.x + desc.offset.x, vertex.y + desc.offset.y};
            }

            // b2ComputeHull geeft count 0 als er geen geldige convexe vorm van te maken is (bijv. alles op een lijn).
            const b2Hull hull = b2ComputeHull(points.data(), static_cast<int>(count));
            if (hull.count == 0)
                return std::nullopt;
            return b2MakePolygon(&hull, 0.0F);
        }

        std::optional<b2Circle> makeCircle(const ShapeDesc& desc) noexcept
        {
            if (!isPositive(desc.radius) || !isFinite(desc.offset))
                return std::nullopt;
            return b2Circle{Box2DConvert::toB2Vec(desc.offset), desc.radius};
        }

        // Een vrij slot (inUse == false), of een nieuw slot achteraan.
        template <typename Slot>
        std::uint32_t allocSlot(std::vector<Slot>& slots)
        {
            for (std::uint32_t index = 0; index < slots.size(); ++index)
            {
                if (!slots[index].inUse)
                    return index;
            }
            slots.emplace_back();
            return static_cast<std::uint32_t>(slots.size() - 1);
        }

        void releaseShapeSlot(ShapeSlot& slot) noexcept
        {
            slot.shapeId = b2ShapeId{};
            slot.owner = BodyHandle{};
            slot.inUse = false;
            ++slot.generation;
        }

        // De handle van een Box2D-shape, of een ongeldige handle als wij hem niet (meer) kennen.
        ShapeHandle findShape(const std::vector<ShapeSlot>& shapes, b2ShapeId shapeId) noexcept
        {
            for (std::uint32_t index = 0; index < shapes.size(); ++index)
            {
                const ShapeSlot& slot = shapes[index];
                if (slot.inUse && B2_ID_EQUALS(slot.shapeId, shapeId))
                    return ShapeHandle{.id = index, .generation = slot.generation};
            }
            return ShapeHandle{};
        }
    } // namespace

    Box2DPhysicsWorld::Box2DPhysicsWorld(Vector2 gravity, int substeps)
        : substeps(substeps)
    {
        if (substeps < 1)
            throw std::invalid_argument("Box2DPhysicsWorld: substeps moet minstens 1 zijn");
        if (!isFinite(gravity))
            throw std::invalid_argument("Box2DPhysicsWorld: gravity moet uit eindige getallen bestaan");

        b2WorldDef worldDef = b2DefaultWorldDef();
        worldDef.gravity = Box2DConvert::toB2Vec(gravity);
        worldId = b2CreateWorld(&worldDef);
    }

    Box2DPhysicsWorld::~Box2DPhysicsWorld()
    {
        b2DestroyWorld(worldId);
    }

    void Box2DPhysicsWorld::step(float deltaTime)
    {
        if (!(deltaTime > 0.0F) || !std::isfinite(deltaTime))
            return;

        b2World_Step(worldId, deltaTime, substeps);
        collectContacts();
    }

    void Box2DPhysicsWorld::setGravity(Vector2 gravity)
    {
        if (isFinite(gravity))
            b2World_SetGravity(worldId, Box2DConvert::toB2Vec(gravity));
    }

    Vector2 Box2DPhysicsWorld::getGravity() const
    {
        return Box2DConvert::toVector2(b2World_GetGravity(worldId));
    }

    BodyHandle Box2DPhysicsWorld::createBody(const BodyDesc& desc)
    {
        if (!isValidBodyDesc(desc))
            return BodyHandle{};

        const b2BodyDef bodyDef = makeBodyDef(desc);
        const std::uint32_t index = allocSlot(bodies);
        BodySlot& slot = bodies[index];
        slot.bodyId = b2CreateBody(worldId, &bodyDef);
        slot.inUse = true;
        return BodyHandle{.id = index, .generation = slot.generation};
    }

    void Box2DPhysicsWorld::destroyBody(BodyHandle body)
    {
        const b2BodyId bodyId = resolveBody(body);
        if (B2_IS_NULL(bodyId))
            return;

        // Box2D ruimt de shapes van de body zelf op; wij geven alleen onze slots vrij.
        for (ShapeSlot& shape : shapes)
        {
            if (shape.inUse && shape.owner == body)
                releaseShapeSlot(shape);
        }

        b2DestroyBody(bodyId);
        BodySlot& slot = bodies[body.id];
        slot.bodyId = b2BodyId{};
        slot.inUse = false;
        ++slot.generation;
    }

    bool Box2DPhysicsWorld::isValid(BodyHandle body) const
    {
        return B2_IS_NON_NULL(resolveBody(body));
    }

    void Box2DPhysicsWorld::setBodyEnabled(BodyHandle body, bool enabled)
    {
        const b2BodyId bodyId = resolveBody(body);
        if (B2_IS_NULL(bodyId))
            return;

        if (enabled)
            b2Body_Enable(bodyId);
        else
            b2Body_Disable(bodyId);
    }

    ShapeHandle Box2DPhysicsWorld::addShape(BodyHandle body, const ShapeDesc& shapeDesc)
    {
        const b2BodyId bodyId = resolveBody(body);
        if (B2_IS_NULL(bodyId) || !isValidMaterial(shapeDesc))
            return ShapeHandle{};

        const b2ShapeDef shapeDef = makeShapeDef(shapeDesc);
        b2ShapeId shapeId{};
        if (shapeDesc.type == ShapeType::Circle)
        {
            const auto circle = makeCircle(shapeDesc);
            if (!circle.has_value())
                return ShapeHandle{};
            shapeId = b2CreateCircleShape(bodyId, &shapeDef, &*circle);
        }
        else
        {
            const auto polygon = makePolygon(shapeDesc);
            if (!polygon.has_value())
                return ShapeHandle{};
            shapeId = b2CreatePolygonShape(bodyId, &shapeDef, &*polygon);
        }

        const std::uint32_t index = allocSlot(shapes);
        ShapeSlot& slot = shapes[index];
        slot.shapeId = shapeId;
        slot.owner = body;
        slot.inUse = true;
        return ShapeHandle{.id = index, .generation = slot.generation};
    }

    void Box2DPhysicsWorld::removeShape(ShapeHandle shape)
    {
        const b2ShapeId shapeId = resolveShape(shape);
        if (B2_IS_NULL(shapeId))
            return;

        b2DestroyShape(shapeId, true); // true: massa van de body opnieuw uitrekenen
        releaseShapeSlot(shapes[shape.id]);
    }

    subsystems::BodyState Box2DPhysicsWorld::getBodyState(BodyHandle body) const
    {
        const b2BodyId bodyId = resolveBody(body);
        if (B2_IS_NULL(bodyId))
            return subsystems::BodyState{};

        subsystems::BodyState state;
        state.position = Box2DConvert::toVector2(b2Body_GetPosition(bodyId));
        state.rotation = Box2DConvert::toRadians(b2Body_GetRotation(bodyId));
        state.linearVelocity = Box2DConvert::toVector2(b2Body_GetLinearVelocity(bodyId));
        state.angularVelocity = b2Body_GetAngularVelocity(bodyId);
        return state;
    }

    void Box2DPhysicsWorld::setBodyTransform(BodyHandle body, Vector2 position, float rotation)
    {
        const b2BodyId bodyId = resolveBody(body);
        if (B2_IS_NULL(bodyId) || !isFinite(position) || !std::isfinite(rotation))
            return;

        b2Body_SetTransform(bodyId, Box2DConvert::toB2Vec(position), Box2DConvert::toB2Rot(rotation));
        // Box2D laat een "slapende" body (lag een tijdje stil) slapen na een teleport. Dan zou hij op de nieuwe
        // plek in de lucht blijven hangen. Wakker maken; voor een static body doet dit niets.
        b2Body_SetAwake(bodyId, true);
    }

    void Box2DPhysicsWorld::setVelocity(BodyHandle body, Vector2 velocity)
    {
        const b2BodyId bodyId = resolveBody(body);
        if (B2_IS_NON_NULL(bodyId) && isFinite(velocity))
            b2Body_SetLinearVelocity(bodyId, Box2DConvert::toB2Vec(velocity));
    }

    void Box2DPhysicsWorld::setAngularVelocity(BodyHandle body, float radiansPerSecond)
    {
        const b2BodyId bodyId = resolveBody(body);
        if (B2_IS_NON_NULL(bodyId) && std::isfinite(radiansPerSecond))
            b2Body_SetAngularVelocity(bodyId, radiansPerSecond);
    }

    void Box2DPhysicsWorld::applyForce(BodyHandle body, Vector2 force)
    {
        const b2BodyId bodyId = resolveBody(body);
        if (B2_IS_NON_NULL(bodyId) && isFinite(force))
            b2Body_ApplyForceToCenter(bodyId, Box2DConvert::toB2Vec(force), true); // true: wakker maken
    }

    void Box2DPhysicsWorld::applyImpulse(BodyHandle body, Vector2 impulse)
    {
        const b2BodyId bodyId = resolveBody(body);
        if (B2_IS_NON_NULL(bodyId) && isFinite(impulse))
            b2Body_ApplyLinearImpulseToCenter(bodyId, Box2DConvert::toB2Vec(impulse), true);
    }

    std::optional<subsystems::RaycastHit> Box2DPhysicsWorld::raycast(Vector2 origin,
                                                                     Vector2 direction,
                                                                     float maxDistance,
                                                                     std::uint32_t layerMask) const
    {
        const float length = std::hypot(direction.x, direction.y);
        if (!isFinite(origin) || !isPositive(length) || !isPositive(maxDistance))
            return std::nullopt;

        const b2Vec2 translation{direction.x / length * maxDistance, direction.y / length * maxDistance};

        // Alleen layerMask bepaalt welke shapes de straal raakt: de straal zelf hoort bij elke categorie.
        b2QueryFilter filter = b2DefaultQueryFilter();
        filter.categoryBits = std::numeric_limits<std::uint64_t>::max();
        filter.maskBits = layerMask;

        const b2RayResult result = b2World_CastRayClosest(worldId, Box2DConvert::toB2Vec(origin), translation, filter);
        if (!result.hit)
            return std::nullopt;

        const ShapeHandle shape = findShape(shapes, result.shapeId);
        if (shape.id == ShapeHandle::invalidId)
            return std::nullopt;

        subsystems::RaycastHit hit;
        hit.body = shapes[shape.id].owner;
        hit.shape = shape;
        hit.point = Box2DConvert::toVector2(result.point);
        hit.normal = Box2DConvert::toVector2(result.normal);
        hit.distance = result.fraction * maxDistance;
        return hit;
    }

    std::vector<ContactEvent> Box2DPhysicsWorld::pollContacts()
    {
        return std::exchange(pendingContacts, {});
    }

    void Box2DPhysicsWorld::collectContacts()
    {
        const auto add = [this](ContactKind kind, b2ShapeId shapeA, b2ShapeId shapeB, bool isTrigger)
        {
            // Een end-event kan over een shape gaan die al is verwijderd: die kennen we niet meer, dus overslaan.
            const ShapeHandle handleA = findShape(shapes, shapeA);
            const ShapeHandle handleB = findShape(shapes, shapeB);
            if (handleA.id == ShapeHandle::invalidId || handleB.id == ShapeHandle::invalidId)
                return;

            ContactEvent event;
            event.kind = kind;
            event.shapeA = handleA;
            event.shapeB = handleB;
            event.bodyA = shapes[handleA.id].owner;
            event.bodyB = shapes[handleB.id].owner;
            event.isTrigger = isTrigger;
            pendingContacts.push_back(event);
        };

        const b2ContactEvents contacts = b2World_GetContactEvents(worldId);
        for (const b2ContactBeginTouchEvent& event :
             std::span(contacts.beginEvents, static_cast<std::size_t>(contacts.beginCount)))
            add(ContactKind::Begin, event.shapeIdA, event.shapeIdB, false);
        for (const b2ContactEndTouchEvent& event :
             std::span(contacts.endEvents, static_cast<std::size_t>(contacts.endCount)))
            add(ContactKind::End, event.shapeIdA, event.shapeIdB, false);

        const b2SensorEvents sensors = b2World_GetSensorEvents(worldId);
        for (const b2SensorBeginTouchEvent& event :
             std::span(sensors.beginEvents, static_cast<std::size_t>(sensors.beginCount)))
            add(ContactKind::Begin, event.sensorShapeId, event.visitorShapeId, true);
        for (const b2SensorEndTouchEvent& event :
             std::span(sensors.endEvents, static_cast<std::size_t>(sensors.endCount)))
            add(ContactKind::End, event.sensorShapeId, event.visitorShapeId, true);
    }

    b2BodyId Box2DPhysicsWorld::resolveBody(BodyHandle handle) const
    {
        if (handle.id >= bodies.size())
            return b2_nullBodyId;
        const BodySlot& slot = bodies[handle.id];
        return slot.inUse && slot.generation == handle.generation ? slot.bodyId : b2_nullBodyId;
    }

    b2ShapeId Box2DPhysicsWorld::resolveShape(ShapeHandle handle) const
    {
        if (handle.id >= shapes.size())
            return b2_nullShapeId;
        const ShapeSlot& slot = shapes[handle.id];
        return slot.inUse && slot.generation == handle.generation ? slot.shapeId : b2_nullShapeId;
    }
} // namespace engine::backends
