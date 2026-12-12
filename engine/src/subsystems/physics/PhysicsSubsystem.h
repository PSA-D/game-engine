#pragma once

#include "FixedTimestep.h"
#include "IPhysicsWorld.h"
#include "runtime/RaycastResult.h"
#include "utils/Vector2.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>

namespace engine
{
    class Collider;
    class GameObject;
    class Rigidbody;
    class Scene;
} // namespace engine

namespace engine::subsystems
{
    // Beheert de physics: bezit de physicswereld, laat die met een vaste tijdstap steppen,
    // en houdt de GameObjects (Rigidbody/Collider) en hun bodies in de world gelijk.
    // Zonder backend (world == nullptr) valt hij terug op een NullPhysicsWorld.
    //
    // update(): syncBodies → pushToWorld → step(s) → writeBackTransforms → dispatchContacts.
    class PhysicsSubsystem
    {
    public:
        static constexpr float maxAccumulatedTime{0.25F};
        PhysicsSubsystem(std::unique_ptr<IPhysicsWorld> world, float fixedStep);
        void update(float deltaTime, Scene& scene);
        void setGravity(Vector2 gravity);
        [[nodiscard]] Vector2 getGravity() const;

        // De dichtstbijzijnde collider op de straal, als GameObject + Collider (voor de Physics-facade).
        // Ziet de world zoals na de laatste update(). Geeft alleen objecten terug die nog in de actieve Region
        // van scene staan en een collider die nog aan staat: tussen twee updates kan de game iets weggehaald hebben.
        [[nodiscard]] std::optional<RaycastResult> raycast(
            Vector2 origin, Vector2 direction, float maxDistance, std::uint32_t layerMask, const Scene& scene) const;

    private:
        struct Signature
        {
            const Rigidbody* rigidbody{nullptr};
            std::uint32_t rigidbodyRevision{0};
            std::vector<std::pair<const Collider*, std::uint32_t>> colliders;
            friend bool operator==(const Signature&, const Signature&) = default;
        };

        // Wat physics van een GameObject weet
        struct BodyEntry
        {
            BodyHandle handle;
            Signature signature;
            std::vector<ShapeHandle> shapes;
            GameObject* gameObject{nullptr}; // alleen geldig tijdens update()
            Rigidbody* rigidbody{nullptr};   // alleen geldig tijdens update()
            bool rigidbodyEnabled{true};
            Vector2 lastPosition{};
            float lastRotation{0.0F};
            bool seen{false};
        };

        // Welke collider en welk GameObject bij een shape in de world horen
        struct ShapeEntry
        {
            ShapeHandle handle;
            Collider* collider{nullptr};
            std::uint64_t objectId{0};
        };

        void syncBodies(Scene& scene);
        void pushToWorld(float frameTime);
        void writeBackTransforms();
        void dispatchContacts();

        [[nodiscard]] static std::vector<GameObject*> collectPhysicsObjects(Scene& scene);
        [[nodiscard]] static Signature makeSignature(GameObject& gameObject);
        [[nodiscard]] BodyEntry createBodyFor(GameObject& gameObject, Signature signature);
        void destroyEntry(BodyEntry& entry);
        [[nodiscard]] const ShapeEntry* findShape(ShapeHandle handle) const;
        void notify(const ShapeEntry& self, const ShapeEntry& other, const ContactEvent& event);

        std::unique_ptr<IPhysicsWorld> world;
        FixedTimestep timestep;
        std::unordered_map<std::uint64_t, BodyEntry> bodyByObject;
        std::unordered_map<std::uint32_t, ShapeEntry> colliderByShape;
    };
} // namespace engine::subsystems
