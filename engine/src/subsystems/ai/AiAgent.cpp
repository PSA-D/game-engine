#include "subsystems/ai/AiAgent.h"

#include "runtime/GameObject.h"

#include <memory>

namespace engine::subsystems
{
    AiAgent::AiAgent(GameObject& owner) noexcept
        : Component(owner)
    {
    }

    AiAgent::AiAgent(GameObject& owner, AgentHandle agentHandle) noexcept
        : Component(owner)
        , agent(agentHandle)
    {
    }

    void AiAgent::setHandle(AgentHandle newAgent) noexcept
    {
        agent = newAgent;
    }

    AgentHandle AiAgent::getHandle() const noexcept
    {
        return agent;
    }

    std::unique_ptr<Component> AiAgent::clone(GameObject& newOwner) const
    {
        auto result = std::make_unique<AiAgent>(newOwner);
        result->setEnabled(isEnabled());
        return result;
    }
} // namespace engine::subsystems
