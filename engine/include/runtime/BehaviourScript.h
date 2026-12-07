#pragma once

#include "Component.h"

namespace engine
{
    class Collider;
    struct Collision;

    class BehaviourScript : public Component
    {
    public:
        explicit BehaviourScript(GameObject& owner) noexcept;
        ~BehaviourScript() override = default;

        void notifyCollisionEnter(const Collision& collision);
        void notifyCollisionExit(const Collision& collision);
        void notifyTriggerEnter(Collider& other);
        void notifyTriggerExit(Collider& other);

        void update();
        void destroy();

        virtual void onStart();
        virtual void onUpdate();
        virtual void onDestroy();

    protected:
        virtual void onCollisionEnter(const Collision& collision);
        virtual void onCollisionExit(const Collision& collision);
        virtual void onTriggerEnter(Collider& other);
        virtual void onTriggerExit(Collider& other);

    private:
        bool started{false};
    };
} // namespace engine
