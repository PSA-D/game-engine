#include "runtime/BehaviourScript.h"

#include "runtime/Collision.h"

namespace engine
{
    BehaviourScript::BehaviourScript(GameObject& owner) noexcept
        : Component(owner)
    {
    }

    void BehaviourScript::notifyCollisionEnter(const Collision& collision)
    {
        if (isEnabled())
            onCollisionEnter(collision);
    }

    void BehaviourScript::notifyCollisionExit(const Collision& collision)
    {
        if (isEnabled())
            onCollisionExit(collision);
    }

    void BehaviourScript::notifyTriggerEnter(Collider& other)
    {
        if (isEnabled())
            onTriggerEnter(other);
    }

    void BehaviourScript::notifyTriggerExit(Collider& other)
    {
        if (isEnabled())
            onTriggerExit(other);
    }

    void BehaviourScript::update()
    {
        if (!isEnabled())
        {
            return;
        }

        if (!started)
        {
            onStart();
            started = true;
        }
        onUpdate();
    }

    void BehaviourScript::destroy()
    {
        if (started)
        {
            onDestroy();
            started = false;
        }
    }

    void BehaviourScript::onStart() {}

    void BehaviourScript::onUpdate() {}

    void BehaviourScript::onDestroy() {}

    void BehaviourScript::onCollisionEnter(const Collision& collision)
    {
        static_cast<void>(collision);
    }

    void BehaviourScript::onCollisionExit(const Collision& collision)
    {
        static_cast<void>(collision);
    }

    void BehaviourScript::onTriggerEnter(Collider& other)
    {
        static_cast<void>(other);
    }

    void BehaviourScript::onTriggerExit(Collider& other)
    {
        static_cast<void>(other);
    }
} // namespace engine
