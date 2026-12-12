#pragma once

#include "AgentHandle.h"
#include "runtime/Component.h"

#include <memory>

namespace engine
{
    class GameObject;
}

namespace engine::subsystems
{
    class AiAgent final : public Component
    {
    public:
        explicit AiAgent(GameObject& owner) noexcept;
        AiAgent(GameObject& owner, AgentHandle agent) noexcept;

        void setHandle(AgentHandle newAgent) noexcept;
        [[nodiscard]] AgentHandle getHandle() const noexcept;
        [[nodiscard]] std::unique_ptr<Component> clone(GameObject& newOwner) const override;

    private:
        AgentHandle agent;
    };
} // namespace engine::subsystems
