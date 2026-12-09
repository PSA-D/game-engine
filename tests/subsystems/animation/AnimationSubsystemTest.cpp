#include "subsystems/animation/AnimationSubsystem.h"

#include "runtime/GameObject.h"
#include "runtime/Scene.h"
#include "subsystems/animation/ITween.h"
#include "subsystems/animation/TweenHandle.h"
#include "subsystems/assets/AssetManager.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <memory>

using engine::GameObject;
using engine::Scene;
using engine::subsystems::AnimationSubsystem;
using engine::subsystems::ITween;
using engine::subsystems::TweenHandle;
using engine::subsystems::assets::AssetManager;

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
        AnimationSubsystem subsystem{reinterpret_cast<AssetManager*>(rawAssets)};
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
