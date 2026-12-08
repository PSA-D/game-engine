#include "ShapeConversion.h"

#include "runtime/BoxCollider.h"
#include "runtime/CircleCollider.h"
#include "runtime/Collider.h"
#include "runtime/PolygonCollider.h"

#include <cmath>
#include <cstddef>
#include <numbers>
#include <stdexcept>

namespace engine::subsystems
{
    ShapeDesc toShapeDesc(const Collider& collider)
    {
        ShapeDesc desc;

        if (const auto* box = dynamic_cast<const BoxCollider*>(&collider))
        {
            desc.type = ShapeType::Box;
            desc.size = box->getSize();
        }
        else if (const auto* circle = dynamic_cast<const CircleCollider*>(&collider))
        {
            desc.type = ShapeType::Circle;
            desc.radius = circle->getRadius();
        }
        else if (const auto* polygon = dynamic_cast<const PolygonCollider*>(&collider))
        {
            desc.type = ShapeType::Polygon;
            desc.vertices = polygon->getVertices();
        }
        else
        {
            throw std::invalid_argument("toShapeDesc: onbekend Collider-type");
        }

        desc.offset = collider.getOffset();
        desc.isTrigger = collider.isTrigger();
        desc.layer = collider.getLayer();
        desc.collidesWith = collider.getCollidesWith();
        desc.friction = collider.getFriction();
        desc.bounciness = collider.getBounciness();
        return desc;
    }

    float computeArea(const ShapeDesc& shape)
    {
        switch (shape.type)
        {
        case ShapeType::Box:
            return shape.size.x * shape.size.y;
        case ShapeType::Circle:
            return std::numbers::pi_v<float> * shape.radius * shape.radius;
        case ShapeType::Polygon:
        {
            const std::size_t count = shape.vertices.size();
            float twiceArea = 0.0F;
            for (std::size_t i = 0; i < count; ++i)
            {
                const Vector2& current = shape.vertices[i];
                const Vector2& next = shape.vertices[(i + 1) % count];
                twiceArea += (current.x * next.y) - (next.x * current.y);
            }
            return std::abs(twiceArea) / 2.0F;
        }
        }
        return 0.0F;
    }

    void applyMass(std::vector<ShapeDesc>& shapes, float mass)
    {
        float totalArea = 0.0F;
        for (ShapeDesc& shape : shapes)
        {
            if (shape.isTrigger)
                shape.density = 0.0F;
            else
                totalArea += computeArea(shape);
        }

        if (totalArea <= 0.0F)
            return;

        const float density = mass / totalArea;
        for (ShapeDesc& shape : shapes)
        {
            if (!shape.isTrigger)
                shape.density = density;
        }
    }
} // namespace engine::subsystems
