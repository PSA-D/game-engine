#include "subsystems/ai/FollowTarget.h"

#include "runtime/GameObject.h"

#include <memory>

namespace engine::subsystems
{
    FollowTarget::FollowTarget(GameObject& owner) noexcept
        : Component(owner)
    {
    }

    FollowTarget::FollowTarget(GameObject& owner, AgentHandle agentHandle, GameObject& target) noexcept
        : Component(owner)
        , agent(agentHandle)
        , targetObjectId(target.getId())
    {
    }

    FollowTarget::FollowTarget(GameObject& owner, GameObject& target) noexcept
        : Component(owner)
        , targetObjectId(target.getId())
    {
    }

    void FollowTarget::setAgent(AgentHandle newAgent) noexcept
    {
        agent = newAgent;
    }

    AgentHandle FollowTarget::getAgent() const noexcept
    {
        return agent;
    }

    void FollowTarget::setTarget(GameObject& target) noexcept
    {
        targetObjectId = target.getId();
    }

    void FollowTarget::clearTarget() noexcept
    {
        targetObjectId.reset();
    }

    std::optional<std::uint64_t> FollowTarget::getTargetObjectId() const noexcept
    {
        return targetObjectId;
    }

    std::unique_ptr<Component> FollowTarget::clone(GameObject& newOwner) const
    {
        auto result = std::make_unique<FollowTarget>(newOwner);
        result->targetObjectId = targetObjectId;
        result->setEnabled(isEnabled());
        return result;
    }
} // namespace engine::subsystems
