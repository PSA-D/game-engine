#include "subsystems/animation/AnimationSubsystem.h"

#include "runtime/Animator.h"
#include "runtime/SpriteRenderer.h"
#include "subsystems/assets/AnimationClip.h"

#include <cstdint>
#include <utility>

namespace engine::subsystems
{
    AnimationSubsystem::AnimationSubsystem(assets::AssetManager* assetManager)
        : assets(assetManager)
    {
    }

    void AnimationSubsystem::update(float deltaTime, const Scene& scene)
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
            TweenSlot& slot = tweens.at(index);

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

    void AnimationSubsystem::removeTweensOf(const GameObject& target)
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

    void AnimationSubsystem::applyFrame(GameObject& gameObject, const assets::AnimationClip& clip, float elapsed) const
    {
        if (auto* sprite = gameObject.getComponent<SpriteRenderer>())
        {
            std::size_t frame = clip.getFrame(elapsed);
            sprite->setSourceRect(clip.getFrameRect(frame));

            TextureHandle texture = clip.getTexture();
            if (texture != sprite->getTextureHandle())
                sprite->setTextureHandle(texture);
        }
    }

    void AnimationSubsystem::updateAnimators(const Scene& scene, float deltaTime) const
    {
        for (GameObject* gameObject : scene.collectActiveGameObjects())
        {
            auto* animator = gameObject->getComponent<Animator>();
            if (animator == nullptr || animator->getPlaybackState() != PlaybackState::Playing)
            {
                continue;
            }

            const assets::AnimationClip& clip = assets->getAnimationClip(animator->getCurrentClip());
            animator->update(deltaTime);

            if (clip.isFinished(animator->getElapsedTime()))
            {
                animator->finish();
            }

            applyFrame(*gameObject, clip, animator->getElapsedTime());
        }
    }

    void AnimationSubsystem::updateTweens(float deltaTime)
    {
        for (std::size_t i = 0; i < tweens.size(); ++i)
        {
            auto& slot = tweens.at(i);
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

        TweenSlot& slot = tweens.at(handle.id - 1);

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
