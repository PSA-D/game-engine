#include "runtime/Transform.h"

#include "runtime/GameObject.h"

#include <cmath>

namespace engine
{
    Transform::Transform(GameObject& ownerObject) noexcept
        : Component(ownerObject)
    {
    }

    void Transform::setLocalPosition(const Vector2& position) noexcept
    {
        localPosition = position;
    }

    const Vector2& Transform::getLocalPosition() const noexcept
    {
        return localPosition;
    }

    void Transform::setLocalRotation(float rotationRadians) noexcept
    {
        localRotation = rotationRadians;
    }

    float Transform::getLocalRotation() const noexcept
    {
        return localRotation;
    }

    void Transform::setLocalScale(const Vector2& scale) noexcept
    {
        localScale = scale;
    }

    const Vector2& Transform::getLocalScale() const noexcept
    {
        return localScale;
    }

    Vector2 Transform::getWorldPosition() const
    {
        const Matrix3 world = getWorldTransform();
        return {world.at(0, 2), world.at(1, 2)};
    }

    float Transform::getWorldRotation() const
    {
        const Matrix3 world = getWorldTransform();
        return std::atan2(world.at(1, 0), world.at(0, 0));
    }

    Vector2 Transform::getWorldScale() const
    {
        const Matrix3 world = getWorldTransform();
        const float scaleX = std::hypot(world.at(0, 0), world.at(1, 0));
        const float scaleY = std::hypot(world.at(0, 1), world.at(1, 1));
        if (scaleX == 0.0F)
        {
            return {0.0F, scaleY};
        }
        const float determinant = world.at(0, 0) * world.at(1, 1) - world.at(0, 1) * world.at(1, 0);
        return {scaleX, determinant / scaleX};
    }

    void Transform::setWorldPosition(const Vector2& position)
    {
        const GameObject* parent = getOwner().getParent();
        if (parent == nullptr)
        {
            localPosition = position;
            return;
        }

        // De inverse van de wereldmatrix van de parent draait schuiven, draaien en schalen terug.
        const auto inverse = parent->getTransform().getWorldTransform().inverse();
        if (!inverse.has_value())
            return;

        const Matrix3& m = *inverse;
        localPosition = {(m.at(0, 0) * position.x) + (m.at(0, 1) * position.y) + m.at(0, 2),
                         (m.at(1, 0) * position.x) + (m.at(1, 1) * position.y) + m.at(1, 2)};
    }

    void Transform::setWorldRotation(float rotationRadians)
    {
        const GameObject* parent = getOwner().getParent();
        if (parent == nullptr)
        {
            localRotation = rotationRadians;
            return;
        }

        // Aftrekken van de parent-rotatie klopt alleen bij een uniforme scale. Een niet-uniforme scale
        // (bijv. {2, 1}) vervormt hoeken. Daarom: de gewenste richting met de inverse van de
        // parent-wereldmatrix terugrekenen naar lokaal, als richting (zonder verschuiving).
        const auto inverse = parent->getTransform().getWorldTransform().inverse();
        if (!inverse.has_value())
            return;

        const Matrix3& m = *inverse;
        const float worldX = std::cos(rotationRadians);
        const float worldY = std::sin(rotationRadians);
        float localX = (m.at(0, 0) * worldX) + (m.at(0, 1) * worldY);
        float localY = (m.at(1, 0) * worldX) + (m.at(1, 1) * worldY);

        // Bij een gespiegelde eigen x-scale wijst de lokale x-as de andere kant op (zie getWorldRotation).
        if (localScale.x < 0.0F)
        {
            localX = -localX;
            localY = -localY;
        }
        localRotation = std::atan2(localY, localX);
    }

    Matrix3 Transform::getWorldTransform() const
    {
        const float cosine = std::cos(localRotation);
        const float sine = std::sin(localRotation);
        const Matrix3 local{std::array<float, Matrix3::ARRAY_SIZE>{
            cosine * localScale.x,
            -sine * localScale.y,
            localPosition.x,
            sine * localScale.x,
            cosine * localScale.y,
            localPosition.y,
            0.0F,
            0.0F,
            1.0F,
        }};

        const GameObject* parent = getOwner().getParent();
        if (parent == nullptr)
        {
            return local;
        }
        return parent->getTransform().getWorldTransform() * local;
    }
} // namespace engine
