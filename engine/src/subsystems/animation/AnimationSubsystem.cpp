#include "subsystems/animation/AnimationSubsystem.h"

#include <cstddef>
#include <utility>

namespace engine::subsystems
{
    AnimationSubsystem::AnimationSubsystem(assets::AssetManager& assetManager)
        : assets(&assetManager)
    {
    }

    void AnimationSubsystem::update(float deltaTime, Scene& scene)
    {
        updateAnimators(scene, deltaTime);
        updateTweens(deltaTime);
    }

    TweenHandle AnimationSubsystem::addTween(std::unique_ptr<ITween> tween)
    {
        if (!tween)
        {
            return {};
        }

        for (std::size_t index = 0; index < tweens.size(); ++index)
        {
            TweenSlot& slot = tweens[index];

            if (!slot.tween)
            {
                ++slot.generation;
                slot.tween = std::move(tween);

                return TweenHandle{.id = static_cast<std::uint32_t>(index + 1), .generation = slot.generation};
            }
        }

        TweenSlot slot;
        slot.tween = std::move(tween);
        slot.generation = 1;

        tweens.push_back(std::move(slot));

        return TweenHandle{.id = static_cast<std::uint32_t>(tweens.size()), .generation = 1};
    }

    void AnimationSubsystem::removeTween(TweenHandle handle)
    {
        TweenSlot* slot = resolve(handle);

        if (slot == nullptr)
        {
            return;
        }

        slot->tween.reset();
    }

    void AnimationSubsystem::removeTweensOf(const engine::GameObject& target)
    {
        for (auto& slot : tweens)
        {
            if (!slot.tween)
            {
                continue;
            }

            if (slot.tween->getTarget() == &target)
            {
                slot.tween.reset();
            }
        }
    }

    void AnimationSubsystem::updateAnimators(Scene& scene, float deltaTime)
    {
        (void)scene;
        (void)deltaTime;

        /*
         * Animator support komt later.
         * Verwachte implementatie:
         *
         * for (GameObject* gameObject : scene.collectActiveGameObjects())
         * {
         *     if (auto* animator =
         *         gameObject->getComponent<Animator>())
         *     {
         *         animator->update(deltaTime, assets);
         *     }
         * }
         */
    }

    void AnimationSubsystem::updateTweens(float deltaTime)
    {
        for (auto& slot : tweens)
        {
            if (!slot.tween)
            {
                continue;
            }

            slot.tween->update(deltaTime);

            if (slot.tween->isFinished())
            {
                slot.tween.reset();
            }
        }
    }

    TweenSlot* AnimationSubsystem::resolve(TweenHandle handle)
    {
        if (handle.id == 0 || handle.id > tweens.size())
        {
            return nullptr;
        }

        TweenSlot& slot = tweens[handle.id - 1];

        if (!slot.tween)
        {
            return nullptr;
        }

        if (slot.generation != handle.generation)
        {
            return nullptr;
        }

        return &slot;
    }
} // namespace engine::subsystems
