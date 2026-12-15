#pragma once

#include "facades/InputFacade.h"
#include "facades/TweenFacade.h"
#include "runtime/Component.h"
#include "runtime/IKeyListener.h"
#include "runtime/SpriteRenderer.h"

#include <iostream>

class TweenDemoController final : public engine::IKeyListener, public engine::Component
{
public:
    explicit TweenDemoController(engine::GameObject& gameObject)
        : Component(gameObject)
    {
        engine::InputFacade::addKeyListener(this);
        startIdlePulse();
    }

    ~TweenDemoController() override
    {
        engine::InputFacade::removeKeyListener(this);
    }

    void onKeyDown(engine::KeyCode key) override
    {
        switch (key)
        {
        case engine::KeyCode::Num1: // Move & spin smoothly to the left
            std::cout << "[TweenDemo] Moving left (EaseOut) + rotating\n";
            engine::TweenFacade::moveTo(getOwner(), {-2.5F, -1.6F}, 0.8F, engine::Easing::EaseOut);
            engine::TweenFacade::rotateTo(getOwner(), -3.14159F, 0.8F, engine::Easing::EaseInOut);
            break;

        case engine::KeyCode::Num2: // Move & spin smoothly to the right (interrupts active move/rotate)
            std::cout << "[TweenDemo] Moving right (EaseIn) + rotating\n";
            engine::TweenFacade::moveTo(getOwner(), {2.5F, -1.6F}, 1.0F, engine::Easing::EaseIn);
            engine::TweenFacade::rotateTo(getOwner(), 3.14159F, 0.8F, engine::Easing::EaseInOut);
            break;

        case engine::KeyCode::Num3: // Bounce scale up and back down via onComplete
            std::cout << "[TweenDemo] Scale pop (onComplete chain)\n";
            engine::TweenFacade::scaleTo(
                getOwner(),
                {1.5F, 1.5F},
                0.25F,
                engine::Easing::EaseOut,
                [this] { engine::TweenFacade::scaleTo(getOwner(), {1.0F, 1.0F}, 0.35F, engine::Easing::EaseInOut); });
            break;

        case engine::KeyCode::Num4: // Cancel all active tweens on this object
            std::cout << "[TweenDemo] Cancelled all tweens on Tween Sprite\n";
            engine::TweenFacade::cancelAll(getOwner());
            break;

        default:
            break;
        }
    }

    void onKeyUp(engine::KeyCode /*key*/) override {}

private:
    // Uses generic TweenFacade::to<float> to continuously pulse the sprite's alpha channel
    void startIdlePulse()
    {
        engine::TweenFacade::to<float>(
            getOwner(),
            100.0F,
            255.0F,
            1.0F,
            [this](const float& alpha)
            {
                if (auto* sprite = getOwner().getComponent<engine::SpriteRenderer>())
                {
                    engine::SpriteDrawParams params = sprite->getDrawParams();
                    params.tint.a = static_cast<std::uint8_t>(alpha);
                    sprite->setDrawParams(params);
                }
            },
            engine::Easing::EaseInOut,
            [this] { startIdleFadeOut(); });
    }

    void startIdleFadeOut()
    {
        engine::TweenFacade::to<float>(
            getOwner(),
            255.0F,
            100.0F,
            1.0F,
            [this](const float& alpha)
            {
                if (auto* sprite = getOwner().getComponent<engine::SpriteRenderer>())
                {
                    engine::SpriteDrawParams params = sprite->getDrawParams();
                    params.tint.a = static_cast<std::uint8_t>(alpha);
                    sprite->setDrawParams(params);
                }
            },
            engine::Easing::EaseInOut,
            [this] { startIdlePulse(); });
    }
};
