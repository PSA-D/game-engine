#pragma once

#include "utils/BodyType.h"
#include "utils/Vector2.h"

#include <cstdint>
#include <limits>
#include <vector>

namespace engine::subsystems
{
    // Verwijzing naar een body in de world
    struct BodyHandle
    {
        static constexpr std::uint32_t invalidId{std::numeric_limits<std::uint32_t>::max()};
        std::uint32_t id{invalidId};
        std::uint32_t generation{0};
        friend constexpr bool operator==(const BodyHandle&, const BodyHandle&) = default;
    };

    struct ShapeHandle
    {
        static constexpr std::uint32_t invalidId{std::numeric_limits<std::uint32_t>::max()};
        std::uint32_t id{invalidId};
        std::uint32_t generation{0};
        friend constexpr bool operator==(const ShapeHandle&, const ShapeHandle&) = default;
    };

    enum class ShapeType : std::uint8_t
    {
        Box,
        Circle,
        Polygon
    };
    enum class ContactKind : std::uint8_t
    {
        Begin,
        End
    };

    struct BodyDesc
    {
        BodyType type{BodyType::Dynamic};
        Vector2 position{};
        float rotation{0.0F};
        float gravityScale{1.0F};
        float linearDamping{0.0F};
        float angularDamping{0.0F};
        bool fixedRotation{false};
    };

    // Box: size (hele breedte/hoogte; de backend rekent zelf om naar half-extents) / Circle: radius /
    // Polygon: vertices (convex, 3..8). density wordt door PhysicsSubsystem uit de Rigidbody-massa berekend.
    struct ShapeDesc
    {
        static constexpr std::uint32_t allLayers{std::numeric_limits<std::uint32_t>::max()};
        static constexpr float defaultFriction{0.4F};

        ShapeType type{ShapeType::Box};
        Vector2 size{};
        float radius{0.0F};
        std::vector<Vector2> vertices;
        Vector2 offset{};
        bool isTrigger{false};
        std::uint8_t layer{0};
        std::uint32_t collidesWith{allLayers}; // bitmask: met welke layers deze shape botst
        float density{1.0F};
        float friction{defaultFriction};
        float bounciness{0.0F};
    };

    struct BodyState
    {
        Vector2 position{};
        float rotation{0.0F};
        Vector2 linearVelocity{};
        float angularVelocity{0.0F};
    };

    struct ContactEvent
    {
        ContactKind kind{ContactKind::Begin};
        BodyHandle bodyA;
        BodyHandle bodyB;
        ShapeHandle shapeA;
        ShapeHandle shapeB;
        bool isTrigger{false};
    };

    struct RaycastHit
    {
        BodyHandle body;
        ShapeHandle shape;
        Vector2 point{};
        Vector2 normal{};
        float distance{0.0F};
    };
} // namespace engine::subsystems

