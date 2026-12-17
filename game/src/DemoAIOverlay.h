#pragma once

#include "facades/InputFacade.h"
#include "runtime/BehaviourScript.h"
#include "runtime/GameObject.h"
#include "runtime/Region.h"
#include "runtime/SpriteRenderer.h"
#include "subsystems/ai/AISubsystem.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

namespace demo
{
    class AIOverlay final : public engine::BehaviourScript
    {
    public:
        AIOverlay(engine::GameObject& owner,
                  engine::subsystems::AISubsystem& ai,
                  engine::TextureHandle texture,
                  std::vector<engine::subsystems::AgentHandle> agents)
            : BehaviourScript(owner)
            , ai_(ai)
            , texture_(texture)
            , agents_(std::move(agents))
        {
        }

        void onUpdate() override
        {
            if (engine::InputFacade::getKeyDown(engine::KeyCode::F11))
            {
                setVisible(!visible_);
                std::cout << "[AI] Navigation overlay " << (visible_ ? "on" : "off") << '\n';
            }
            if (visible_)
                refresh();
        }

        void setVisible(bool visible)
        {
            visible_ = visible;
            if (!visible_)
                for (auto* sprite : sprites_)
                    sprite->setEnabled(false);
        }

        void refresh()
        {
            if (!visible_)
                return;
            std::size_t used = 0;
            const auto& graph = ai_.getNavGraph();
            std::set<std::pair<std::uint32_t, std::uint32_t>> edges;
            for (std::uint32_t node = 0; node < graph.getNodeCount(); ++node)
            {
                const auto position = graph.getNodePosition(node);
                if (!position)
                    throw std::logic_error("AI overlay encountered an invalid graph node");
                for (const auto& edge : graph.getNeighbors(node))
                {
                    if (!edges.emplace(std::min(node, edge.to), std::max(node, edge.to)).second)
                        continue;
                    const auto end = graph.getNodePosition(edge.to);
                    if (!end)
                        throw std::logic_error("AI overlay encountered an invalid graph edge");
                    drawLine(used, *position, *end, {160, 170, 180, 255}, 2.0F, 0);
                }
            }
            for (std::uint32_t node = 0; node < graph.getNodeCount(); ++node)
            {
                const auto position = graph.getNodePosition(node);
                if (!position)
                    throw std::logic_error("AI overlay encountered an invalid graph node");
                drawPoint(used, *position, graph.isNodeAvailable(node) ? engine::Color{240, 240, 240, 255}
                                                                       : engine::Color{255, 75, 75, 255});
            }

            constexpr std::array<engine::Color, 3> colors{
                engine::Color{255, 100, 230, 255}, engine::Color{80, 225, 255, 255}, engine::Color{180, 255, 100, 255}};
            for (std::size_t i = 0; i < agents_.size(); ++i)
            {
                const auto state = ai_.getAgentState(agents_[i]);
                const auto path = ai_.getAgentPath(agents_[i]);
                if (!state || !path)
                    throw std::logic_error("AI overlay encountered an invalid agent");
                if (path->empty())
                    continue;

                const float offset = 0.55F + static_cast<float>(i) * 0.18F;
                const auto color = colors[i % colors.size()];
                engine::Vector2 previous{state->position.x, state->position.y - offset};
                drawLine(used, state->position, previous, color, 3.0F, 2);
                for (const auto node : *path)
                {
                    const auto position = graph.getNodePosition(node);
                    if (!position)
                        throw std::logic_error("AI overlay encountered an invalid path node");
                    const engine::Vector2 next{position->x, position->y - offset};
                    drawLine(used, previous, next, color, 3.0F, 2);
                    previous = next;
                }
                const auto destination = graph.getNodePosition(path->back());
                if (!destination)
                    throw std::logic_error("AI overlay encountered an invalid path destination");
                drawLine(used, previous, *destination, color, 3.0F, 2);
            }
            for (std::size_t i = used; i < sprites_.size(); ++i)
                sprites_[i]->setEnabled(false);
        }

    private:
        engine::SpriteRenderer& nextSprite(std::size_t& used)
        {
            if (used == sprites_.size())
            {
                auto& object = getOwner().getRegion().createGameObject("AI debug primitive");
                auto& sprite = object.addComponent<engine::SpriteRenderer>(texture_);
                sprites_.push_back(&sprite);
            }
            auto& sprite = *sprites_[used++];
            sprite.setEnabled(true);
            return sprite;
        }

        void drawPoint(std::size_t& used, engine::Vector2 position, engine::Color color)
        {
            auto& sprite = nextSprite(used);
            sprite.getOwner().getTransform().setLocalPosition(position);
            sprite.getOwner().getTransform().setLocalRotation(0.0F);
            engine::SpriteDrawParams params;
            params.destRect.size = {9.0F, 9.0F};
            params.tint = color;
            params.sortingLayer = 20;
            params.orderInLayer = 1;
            sprite.setDrawParams(params);
        }

        void drawLine(std::size_t& used,
                      engine::Vector2 start,
                      engine::Vector2 end,
                      engine::Color color,
                      float thickness,
                      int order)
        {
            const float dx = end.x - start.x;
            const float dy = end.y - start.y;
            const float length = std::hypot(dx, dy);
            if (length <= 0.0001F)
                return;
            auto& sprite = nextSprite(used);
            auto& transform = sprite.getOwner().getTransform();
            transform.setLocalPosition({(start.x + end.x) * 0.5F, (start.y + end.y) * 0.5F});
            transform.setLocalRotation(std::atan2(dy, dx));
            engine::SpriteDrawParams params;
            params.destRect.size = {length * 100.0F, thickness};
            params.tint = color;
            params.sortingLayer = 20;
            params.orderInLayer = order;
            sprite.setDrawParams(params);
        }

        engine::subsystems::AISubsystem& ai_;
        engine::TextureHandle texture_;
        std::vector<engine::subsystems::AgentHandle> agents_;
        std::vector<engine::SpriteRenderer*> sprites_;
        bool visible_{false};
    };
} // namespace demo
