#pragma once

#include "AgentHandle.h"
#include "runtime/Component.h"

#include <cstdint>
#include <memory>
#include <optional>

namespace engine
{
    class GameObject;
}

namespace engine::subsystems
{
    class FollowTarget final : public Component
    {
    public:
        explicit FollowTarget(GameObject& owner) noexcept;
        FollowTarget(GameObject& owner, AgentHandle agent, GameObject& target) noexcept;
        FollowTarget(GameObject& owner, GameObject& target) noexcept;

        void setAgent(AgentHandle newAgent) noexcept;
        [[nodiscard]] AgentHandle getAgent() const noexcept;
        void setTarget(GameObject& target) noexcept;
        void clearTarget() noexcept;
        [[nodiscard]] std::optional<std::uint64_t> getTargetObjectId() const noexcept;
        [[nodiscard]] std::unique_ptr<Component> clone(GameObject& newOwner) const override;

    private:
        AgentHandle agent;
        std::optional<std::uint64_t> targetObjectId;
    };
} // namespace engine::subsystems
