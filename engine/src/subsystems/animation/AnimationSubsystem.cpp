#include "subsystems/animation/AnimationSubsystem.h"

#include "runtime/Animator.h"
#include "runtime/SpriteRenderer.h"
#include "subsystems/assets/AnimationClip.h"

#include <cstdint>
#include <utility>

namespace engine::subsystems
{
    AnimationSubsystem::AnimationSubsystem(assets::AssetManager& assetManager)
        : assets(assetManager)
    {
    }

    void AnimationSubsystem::update(float deltaTime, const std::vector<Scene*>& scenes)
    {
        for (const Scene* scene : scenes)
            updateAnimators(*scene, deltaTime);
        updateTweens(deltaTime);
    }

    TweenHandle AnimationSubsystem::addTween(std::unique_ptr<ITween> tween)
    {
        if (!tween)
            return {};

        if (tween->getChannel() != TweenChannel::None && tween->getTarget() != nullptr)
            removeTweensOf(*tween->getTarget(), tween->getChannel());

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
        if (TweenSlot* slot = resolve(handle))
            slot->tween.reset();
    }

    void AnimationSubsystem::removeTweensOf(const GameObject& target)
    {
        for (auto& slot : tweens)
        {
            if (slot.tween && slot.tween->getTarget() == &target)
                slot.tween.reset();
        }
    }

    void AnimationSubsystem::removeTweensOf(const GameObject& target, TweenChannel channel)
    {
        for (auto& slot : tweens)
        {
            if (slot.tween && slot.tween->getTarget() == &target && slot.tween->getChannel() == channel)
                slot.tween.reset();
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
                continue;

            const assets::AnimationClip& clip = assets.getAnimationClip(animator->getCurrentClip());
            animator->update(deltaTime);

            if (clip.isFinished(animator->getElapsedTime()))
                animator->finish();

            applyFrame(*gameObject, clip, animator->getElapsedTime());
        }
    }

    void AnimationSubsystem::updateTweens(float deltaTime)
    {
        for (std::size_t i = 0; i < tweens.size(); ++i)
        {
            if (!tweens.at(i).tween)
                continue;

            // Verwijder de Tween als het GameObject wordt verwijderd
            const GameObject* target = tweens.at(i).tween->getTarget();
            if (target != nullptr && target->isPendingDestroy())
            {
                tweens.at(i).tween.reset();
                continue;
            }

            const std::uint32_t gen = tweens.at(i).generation;
            tweens.at(i).tween->update(deltaTime);

            if (i < tweens.size() && tweens.at(i).tween && tweens.at(i).generation == gen &&
                tweens.at(i).tween->isFinished())
            {
                tweens.at(i).tween.reset();
            }
        }
    }

    TweenSlot* AnimationSubsystem::resolve(TweenHandle handle)
    {
        if (handle.id == 0 || handle.id > tweens.size())
            return nullptr;

        TweenSlot& slot = tweens.at(handle.id - 1);

        if (!slot.tween || slot.generation != handle.generation)
            return nullptr;

        // Geef nullptr terug als het GameObject wordt verwijderd
        if (const GameObject* target = slot.tween->getTarget(); target != nullptr && target->isPendingDestroy())
            return nullptr;

        return &slot;
    }

    bool AnimationSubsystem::tweenIsActive(TweenHandle handle) const
    {
        if (handle.id == 0 || handle.id > tweens.size())
            return false;

        const TweenSlot& slot = tweens.at(handle.id - 1);
        if (!slot.tween || slot.generation != handle.generation)
            return false;

        // Geef false terug als het GameObject wordt verwijderd
        if (const GameObject* target = slot.tween->getTarget(); target != nullptr && target->isPendingDestroy())
            return false;

        return true;
    }
} // namespace engine::subsystems
