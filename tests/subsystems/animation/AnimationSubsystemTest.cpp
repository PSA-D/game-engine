#include "subsystems/animation/AnimationSubsystem.h"

#include "runtime/Animator.h"
#include "runtime/Level.h"
#include "runtime/Region.h"
#include "runtime/Scene.h"
#include "runtime/SpriteRenderer.h"
#include "subsystems/animation/ITween.h"
#include "subsystems/animation/TweenHandle.h"
#include "subsystems/assets/AnimationClip.h"
#include "subsystems/assets/AssetManager.h"
#include "subsystems/assets/SpriteSheet.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <memory>

using Catch::Approx;
using engine::AnimationClipHandle;
using engine::Animator;
using engine::GameObject;
using engine::Level;
using engine::PlaybackState;
using engine::Rect;
using engine::Region;
using engine::Scene;
using engine::SpriteRenderer;
using engine::TextureHandle;
using engine::subsystems::AnimationSubsystem;
using engine::subsystems::ITween;
using engine::subsystems::TweenHandle;
using engine::subsystems::assets::AnimationClip;
using engine::subsystems::assets::AssetManager;
using engine::subsystems::assets::SpriteSheet;

namespace
{
    class StubTween final : public ITween
    {
    public:
        StubTween(const GameObject* target, int finishAfterUpdates, int* updateCount = nullptr)
            : target(target)
            , finishAfterUpdates(finishAfterUpdates)
            , updateCount(updateCount)
        {
        }

        void update(float) override
        {
            ++updates;
            if (updateCount != nullptr)
            {
                ++(*updateCount);
            }
        }

        [[nodiscard]] bool isFinished() const override
        {
            return updates >= finishAfterUpdates;
        }

        [[nodiscard]] const GameObject* getTarget() const override
        {
            return target;
        }

    private:
        const GameObject* target;
        int finishAfterUpdates;
        int updates{0};
        int* updateCount;
    };

    struct SubsystemFixture
    {
        alignas(AssetManager) std::byte rawAssets[sizeof(AssetManager)]{};
        alignas(Scene) std::byte rawScene[sizeof(Scene)]{};
        AnimationSubsystem subsystem{reinterpret_cast<AssetManager&>(rawAssets)};
        Scene& scene{reinterpret_cast<Scene&>(rawScene)};
    };
} // namespace

TEST_CASE("AnimationSubsystem adds, updates, and removes finished tweens", "[animation][subsystem]")
{
    SubsystemFixture fx;

    int updatesA = 0;
    const TweenHandle handleA = fx.subsystem.addTween(std::make_unique<StubTween>(nullptr, 2, &updatesA));
    CHECK(handleA.id != 0);

    fx.subsystem.update(0.1F, fx.scene);
    CHECK(updatesA == 1);

    fx.subsystem.removeTween(handleA);
    fx.subsystem.update(0.1F, fx.scene);
    CHECK(updatesA == 1);
}

TEST_CASE("AnimationSubsystem auto-removes finished tweens and reuses slots", "[animation][subsystem]")
{
    SubsystemFixture fx;

    int updates = 0;
    const TweenHandle first = fx.subsystem.addTween(std::make_unique<StubTween>(nullptr, 1, &updates));

    fx.subsystem.update(0.1F, fx.scene);
    CHECK(updates == 1);

    // First tween finished and was cleared; second update shouldn't run it again
    fx.subsystem.update(0.1F, fx.scene);
    CHECK(updates == 1);

    // Adding another tween should reuse slot 1 with an incremented generation
    const TweenHandle second = fx.subsystem.addTween(std::make_unique<StubTween>(nullptr, 1, &updates));
    CHECK(second.id == first.id);
    CHECK(second.generation > first.generation);
}

TEST_CASE("AnimationSubsystem removeTweensOf removes only matching target tweens", "[animation][subsystem]")
{
    SubsystemFixture fx;

    int tokenA = 0;
    int tokenB = 0;
    const auto* targetA = reinterpret_cast<const GameObject*>(&tokenA);
    const auto* targetB = reinterpret_cast<const GameObject*>(&tokenB);

    int updatesA = 0;
    int updatesB = 0;

    (void)fx.subsystem.addTween(std::make_unique<StubTween>(targetA, 10, &updatesA));
    (void)fx.subsystem.addTween(std::make_unique<StubTween>(targetB, 10, &updatesB));

    fx.subsystem.removeTweensOf(*targetA);
    fx.subsystem.update(0.1F, fx.scene);

    CHECK(updatesA == 0);
    CHECK(updatesB == 1);
}

TEST_CASE("AnimationSubsystem ignores null tweens and stale or invalid handles", "[animation][subsystem]")
{
    SubsystemFixture fx;

    // 1. Null tween returns invalid handle
    const TweenHandle invalidHandle = fx.subsystem.addTween(nullptr);
    CHECK(invalidHandle.id == 0);
    CHECK(invalidHandle.generation == 0);

    // 2. Removing invalid / out-of-range handles is a safe no-op
    fx.subsystem.removeTween(TweenHandle{.id = 0, .generation = 1});
    fx.subsystem.removeTween(TweenHandle{.id = 999, .generation = 1});

    // 3. Stale handle from a finished tween must NOT remove a new tween reusing the same slot
    int updatesFirst = 0;
    int updatesSecond = 0;

    const TweenHandle staleHandle = fx.subsystem.addTween(std::make_unique<StubTween>(nullptr, 1, &updatesFirst));
    fx.subsystem.update(0.1F, fx.scene); // finishes first tween and frees slot 1
    CHECK(updatesFirst == 1);

    const TweenHandle activeHandle = fx.subsystem.addTween(std::make_unique<StubTween>(nullptr, 5, &updatesSecond));
    REQUIRE(activeHandle.id == staleHandle.id);
    REQUIRE(activeHandle.generation != staleHandle.generation);

    // Attempt to remove using the old staleHandle
    fx.subsystem.removeTween(staleHandle);

    // The new tween in slot 1 must still be alive and receive updates
    fx.subsystem.update(0.1F, fx.scene);
    CHECK(updatesSecond == 1);
}
