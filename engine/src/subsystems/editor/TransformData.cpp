#include "TransformData.h"

namespace engine::subsystems
{
    TransformData TransformData::capture(const Transform& transform)
    {
        return TransformData{.position = transform.getLocalPosition(),
                             .rotation = transform.getLocalRotation(),
                             .scale = transform.getLocalScale()};
    }

    void TransformData::applyTo(Transform& transform) const
    {
        transform.setLocalPosition(position);
        transform.setLocalRotation(rotation);
        transform.setLocalScale(scale);
    }
} // namespace engine::subsystems
