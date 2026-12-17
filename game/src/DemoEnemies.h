#pragma once

#include "runtime/BehaviourScript.h"
#include "runtime/GameObject.h"
#include "runtime/Region.h"
#include "runtime/SpriteRenderer.h"
#include "subsystems/ai/AISubsystem.h"
#include "subsystems/ai/AiAgent.h"

#include <algorithm>
#include <iostream>
#include <optional>
#include <stdexcept>

namespace demo
{
    inline constexpr float enemyY{2.2F};

    class EnemyBehaviour final : public engine::BehaviourScript
    {
    public:
        EnemyBehaviour(engine::GameObject& owner,
                       engine::subsystems::AISubsystem& ai,
                       engine::subsystems::AgentHandle agent,
                       engine::GameObject& player,
                       int number) noexcept
            : BehaviourScript(owner)
            , ai_(ai)
            , agent_(agent)
            , player_(player)
            , number_(number)
        {
        }

        void onUpdate() override
        {
            using engine::subsystems::AgentBehavior;
            if (!ai_.setAgentTargetPosition(agent_, {player_.getTransform().getWorldPosition().x, enemyY}))
                throw std::logic_error("Demo enemy has an invalid AI agent");
            const auto state = ai_.getAgentBehavior(agent_);
            if (!state)
                throw std::logic_error("Demo enemy has an invalid AI agent");
            if (state == previousState_)
                return;

            auto* sprite = getOwner().getComponent<engine::SpriteRenderer>();
            if (sprite == nullptr)
                throw std::logic_error("Demo enemy has no sprite");
            auto params = sprite->getDrawParams();
            switch (*state)
            {
            case AgentBehavior::Idle:
                params.tint = {100, 175, 255, 255};
                break;
            case AgentBehavior::Patrol:
                params.tint = {255, 215, 80, 255};
                break;
            case AgentBehavior::Chase:
                params.tint = {255, 95, 95, 255};
                break;
            default:
                throw std::logic_error("Unexpected demo enemy state");
            }
            sprite->setDrawParams(params);
            if (previousState_)
                std::cout << "[AI] Enemy " << number_ << ": " << stateName(*previousState_) << " -> "
                          << stateName(*state) << '\n';
            else
                std::cout << "[AI] Enemy " << number_ << ": " << stateName(*state) << '\n';
            previousState_ = state;
        }

    private:
        static const char* stateName(engine::subsystems::AgentBehavior state)
        {
            using engine::subsystems::AgentBehavior;
            switch (state)
            {
            case AgentBehavior::Idle:
                return "IDLE";
            case AgentBehavior::Patrol:
                return "PATROL";
            case AgentBehavior::Chase:
                return "CHASE";
            default:
                throw std::logic_error("Unexpected demo enemy state");
            }
        }

        engine::subsystems::AISubsystem& ai_;
        engine::subsystems::AgentHandle agent_;
        engine::GameObject& player_;
        int number_;
        std::optional<engine::subsystems::AgentBehavior> previousState_;
    };

    inline std::vector<engine::subsystems::AgentHandle> createEnemies(engine::subsystems::AISubsystem& ai,
                                                                     engine::Region& region,
                                                                     engine::GameObject& player,
                                                                     engine::TextureHandle texture)
    {
        auto& graph = ai.getNavGraph();
        auto previous = graph.addNode({-6.0F, enemyY});
        for (int i = 1; i <= 24; ++i)
        {
            const auto node = graph.addNode({-6.0F + static_cast<float>(i) * 0.5F, enemyY});
            if (!graph.addEdge(previous, node, 0.5F, true))
                throw std::logic_error("Could not connect demo navigation nodes");
            previous = node;
        }

        using engine::subsystems::AgentBehavior;
        using engine::subsystems::NavAgent;
        std::vector<engine::subsystems::AgentHandle> handles;
        for (int i = 0; i < 3; ++i)
        {
            engine::subsystems::AgentDesc description;
            description.position = {1.0F + static_cast<float>(i) * 2.0F, enemyY};
            description.speed = 1.0F + static_cast<float>(i) * 0.2F;
            description.behavior = AgentBehavior::Idle;
            description.patrolPoints = {{description.position.x - 1.0F, enemyY},
                                        {std::min(description.position.x + 1.0F, 5.5F), enemyY}};
            const auto playerNear = [](const NavAgent& agent)
            { return agent.hasTarget() && agent.distanceToTarget() <= 2.5F; };
            description.rules = {
                {AgentBehavior::Idle, AgentBehavior::Chase, playerNear},
                {AgentBehavior::Patrol, AgentBehavior::Chase, playerNear},
                {AgentBehavior::Chase,
                 AgentBehavior::Idle,
                 [](const NavAgent& agent) { return !agent.hasTarget() || agent.distanceToTarget() > 3.5F; }},
                {AgentBehavior::Idle,
                 AgentBehavior::Patrol,
                 [](const NavAgent& agent) { return agent.getStateMachine().getTimeInState() >= 2.0F; }},
            };
            const auto handle = ai.createAgent(description);
            handles.push_back(handle);

            auto& enemy = region.createGameObject("Enemy");
            enemy.getTransform().setLocalPosition(description.position);
            engine::SpriteDrawParams params;
            params.destRect.size = {90.0F, 90.0F};
            params.tint = {100, 175, 255, 255};
            enemy.addComponent<engine::SpriteRenderer>(texture, params);
            enemy.addComponent<engine::subsystems::AiAgent>(handle);
            enemy.addComponent<EnemyBehaviour>(ai, handle, player, i + 1);
        }
        return handles;
    }
} // namespace demo
