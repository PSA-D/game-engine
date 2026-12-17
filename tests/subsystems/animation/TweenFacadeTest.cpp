#include "facades/TweenFacade.h"

#include "core/facades/TweenFacadeBinding.h"
#include "platform/IImageLoader.h"
#include "platform/IPlatformPaths.h"
#include "platform/IRenderer.h"
#include "runtime/GameObject.h"
#include "runtime/Level.h"
#include "runtime/Scene.h"
#include "runtime/SceneManager.h"
#include "runtime/Transform.h"
#include "subsystems/animation/AnimationSubsystem.h"
#include "subsystems/assets/AssetManager.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <stdexcept>

using Catch::Approx;

namespace
{
    class DummyRenderer final : public engine::platform::IRenderer
    {
    public:
        DummyRenderer() = default;

        void clear(const engine::Color&) override {}
        void drawTexture(const engine::platform::ITexture&, const engine::DrawParams&) override {}
        void drawRect(const engine::Rect&, const engine::Color&, bool) override {}
        void present() override {}

        std::unique_ptr<engine::platform::ITexture> createTexture(const engine::ImageData&) override
        {
            return nullptr;
        }

        [[nodiscard]] engine::Vector2 getOutputSize() const override
        {
            return {};
        }

        [[nodiscard]] engine::platform::NativeHandles getNativeHandles() const noexcept override
        {
            return {};
        }
    };

    class DummyImageLoader final : public engine::platform::IImageLoader
    {
    public:
        [[nodiscard]] engine::ImageData loadImage(const std::string&) const override
        {
            return {};
        }
    };

    class DummyPlatformPaths final : public engine::platform::IPlatformPaths
    {
    public:
        [[nodiscard]] std::filesystem::path getAssetRoot() const override
        {
            return ".";
        }
        [[nodiscard]] std::filesystem::path getUserDataPath() const override
        {
            return ".";
        }
    };

    struct ScopedTweenFacadeBinding
    {
        explicit ScopedTweenFacadeBinding(engine::subsystems::AnimationSubsystem& animationSubsystem) noexcept
        {
            engine::bindTweenFacade(animationSubsystem);
        }

        ~ScopedTweenFacadeBinding() noexcept
        {
            engine::unbindTweenFacade();
        }
    };

    void setUpScene(engine::Scene& scene)
    {
        auto& level = scene.createLevel("TestLevel");
        scene.activateLevel(level);
        auto& region = level.createRegion("TestRegion");
        level.activateRegion(region);
    }
} // namespace

TEST_CASE("TweenFacade throws when not bound to AnimationSubsystem", "[TweenFacade]")
{
    engine::unbindTweenFacade();
    engine::EventBus eventBus;
    engine::SceneManager sceneManager{eventBus};
    engine::Scene& scene = sceneManager.createScene("TweenFacade");
    setUpScene(scene);
    auto& target = scene.createGameObject("Target");

    REQUIRE_THROWS_AS(engine::TweenFacade::moveTo(target, {1.0F, 2.0F}, 1.0F), std::logic_error);
    REQUIRE_THROWS_AS(engine::TweenFacade::rotateTo(target, 1.0F, 1.0F), std::logic_error);
    REQUIRE_THROWS_AS(engine::TweenFacade::scaleTo(target, {2.0F, 2.0F}, 1.0F), std::logic_error);
    REQUIRE_THROWS_AS(engine::TweenFacade::to<float>(target, 0.0F, 1.0F, 1.0F, nullptr), std::logic_error);
    REQUIRE_THROWS_AS((void)engine::TweenFacade::isAlive(1), std::logic_error);
    REQUIRE_THROWS_AS(engine::TweenFacade::cancel(1), std::logic_error);
    REQUIRE_THROWS_AS(engine::TweenFacade::cancelAll(target), std::logic_error);
}

TEST_CASE("TweenFacade transform and generic tweens", "[TweenFacade]")
{
    DummyRenderer renderer;
    DummyImageLoader imageLoader;
    DummyPlatformPaths paths;
    engine::subsystems::assets::AssetManager assetManager{renderer, imageLoader, paths};
    engine::subsystems::AnimationSubsystem animationSubsystem{assetManager};
    ScopedTweenFacadeBinding binding{animationSubsystem};
    engine::EventBus eventBus;
    engine::SceneManager sceneManager{eventBus};
    engine::Scene& scene = sceneManager.createScene("TweenFacade");
    setUpScene(scene);

    SECTION("moveTo interpolates position and completes")
    {
        auto& target = scene.createGameObject("Player");
        target.getTransform().setLocalPosition({0.0F, 0.0F});

        bool completed = false;
        const engine::TweenId id = engine::TweenFacade::moveTo(
            target, {10.0F, 20.0F}, 2.0F, engine::Easing::Linear, [&completed]() { completed = true; });

        REQUIRE(id != 0U);
        REQUIRE(engine::TweenFacade::isAlive(id));

        animationSubsystem.update(1.0F, scene);
        REQUIRE(target.getTransform().getLocalPosition().x == Approx(5.0F));
        REQUIRE(target.getTransform().getLocalPosition().y == Approx(10.0F));
        REQUIRE_FALSE(completed);
        REQUIRE(engine::TweenFacade::isAlive(id));

        animationSubsystem.update(1.0F, scene);
        REQUIRE(target.getTransform().getLocalPosition().x == Approx(10.0F));
        REQUIRE(target.getTransform().getLocalPosition().y == Approx(20.0F));
        REQUIRE(completed);
        REQUIRE_FALSE(engine::TweenFacade::isAlive(id));
    }

    SECTION("rotateTo interpolates rotation and completes")
    {
        auto& target = scene.createGameObject("Door");
        target.getTransform().setLocalRotation(0.0F);

        bool completed = false;
        const engine::TweenId id = engine::TweenFacade::rotateTo(
            target, 4.0F, 2.0F, engine::Easing::Linear, [&completed]() { completed = true; });

        animationSubsystem.update(0.5F, scene);
        REQUIRE(target.getTransform().getLocalRotation() == Approx(1.0F));
        REQUIRE_FALSE(completed);

        animationSubsystem.update(1.5F, scene);
        REQUIRE(target.getTransform().getLocalRotation() == Approx(4.0F));
        REQUIRE(completed);
        REQUIRE_FALSE(engine::TweenFacade::isAlive(id));
    }

    SECTION("scaleTo interpolates scale and completes")
    {
        auto& target = scene.createGameObject("Icon");
        target.getTransform().setLocalScale({1.0F, 1.0F});

        bool completed = false;
        const engine::TweenId id = engine::TweenFacade::scaleTo(
            target, {3.0F, 5.0F}, 2.0F, engine::Easing::Linear, [&completed]() { completed = true; });

        animationSubsystem.update(1.0F, scene);
        REQUIRE(target.getTransform().getLocalScale().x == Approx(2.0F));
        REQUIRE(target.getTransform().getLocalScale().y == Approx(3.0F));
        REQUIRE_FALSE(completed);

        animationSubsystem.update(1.0F, scene);
        REQUIRE(target.getTransform().getLocalScale().x == Approx(3.0F));
        REQUIRE(target.getTransform().getLocalScale().y == Approx(5.0F));
        REQUIRE(completed);
        REQUIRE_FALSE(engine::TweenFacade::isAlive(id));
    }

    SECTION("generic to<T> interpolates custom values and allows overlapping tweens")
    {
        auto& target = scene.createGameObject("Camera");
        float valueA = 0.0F;
        float valueB = 0.0F;

        const engine::TweenId idA =
            engine::TweenFacade::to<float>(target, 10.0F, 20.0F, 2.0F, [&valueA](const float& v) { valueA = v; });

        const engine::TweenId idB =
            engine::TweenFacade::to<float>(target, 100.0F, 200.0F, 2.0F, [&valueB](const float& v) { valueB = v; });

        REQUIRE(engine::TweenFacade::isAlive(idA));
        REQUIRE(engine::TweenFacade::isAlive(idB));

        animationSubsystem.update(1.0F, scene);
        REQUIRE(valueA == Approx(15.0F));
        REQUIRE(valueB == Approx(150.0F));
    }

    SECTION("starting a tween on the same channel replaces the previous tween on that target")
    {
        auto& target = scene.createGameObject("Platform");
        target.getTransform().setLocalPosition({0.0F, 0.0F});

        bool firstCompleted = false;
        const engine::TweenId first = engine::TweenFacade::moveTo(
            target, {100.0F, 0.0F}, 2.0F, engine::Easing::Linear, [&firstCompleted]() { firstCompleted = true; });

        animationSubsystem.update(1.0F, scene);
        REQUIRE(target.getTransform().getLocalPosition().x == Approx(50.0F));

        const engine::TweenId second = engine::TweenFacade::moveTo(target, {50.0F, 20.0F}, 2.0F);

        REQUIRE_FALSE(engine::TweenFacade::isAlive(first));
        REQUIRE(engine::TweenFacade::isAlive(second));

        animationSubsystem.update(2.0F, scene);
        REQUIRE_FALSE(firstCompleted);
        REQUIRE(target.getTransform().getLocalPosition().x == Approx(50.0F));
        REQUIRE(target.getTransform().getLocalPosition().y == Approx(20.0F));
    }

    SECTION("different channels run concurrently on the same target")
    {
        auto& target = scene.createGameObject("Crate");
        target.getTransform().setLocalPosition({0.0F, 0.0F});
        target.getTransform().setLocalRotation(0.0F);
        target.getTransform().setLocalScale({1.0F, 1.0F});

        const engine::TweenId moveId = engine::TweenFacade::moveTo(target, {10.0F, 0.0F}, 1.0F);
        const engine::TweenId rotId = engine::TweenFacade::rotateTo(target, 2.0F, 1.0F);
        const engine::TweenId scaleId = engine::TweenFacade::scaleTo(target, {3.0F, 3.0F}, 1.0F);

        REQUIRE(engine::TweenFacade::isAlive(moveId));
        REQUIRE(engine::TweenFacade::isAlive(rotId));
        REQUIRE(engine::TweenFacade::isAlive(scaleId));

        animationSubsystem.update(1.0F, scene);
        REQUIRE(target.getTransform().getLocalPosition().x == Approx(10.0F));
        REQUIRE(target.getTransform().getLocalRotation() == Approx(2.0F));
        REQUIRE(target.getTransform().getLocalScale().x == Approx(3.0F));
    }

    SECTION("cancel stops a tween and generation prevents stale ID collisions on slot reuse")
    {
        auto& target = scene.createGameObject("Enemy");
        target.getTransform().setLocalPosition({0.0F, 0.0F});

        REQUIRE_FALSE(engine::TweenFacade::isAlive(0));
        REQUIRE_NOTHROW(engine::TweenFacade::cancel(0));

        bool completed = false;
        const engine::TweenId firstId = engine::TweenFacade::moveTo(
            target, {10.0F, 0.0F}, 2.0F, engine::Easing::Linear, [&completed]() { completed = true; });

        animationSubsystem.update(0.5F, scene);
        engine::TweenFacade::cancel(firstId);

        REQUIRE_FALSE(engine::TweenFacade::isAlive(firstId));

        animationSubsystem.update(2.0F, scene);
        REQUIRE(target.getTransform().getLocalPosition().x == Approx(2.5F));
        REQUIRE_FALSE(completed);

        const engine::TweenId secondId = engine::TweenFacade::moveTo(target, {20.0F, 0.0F}, 1.0F);
        REQUIRE(firstId != secondId);
        REQUIRE_FALSE(engine::TweenFacade::isAlive(firstId));
        REQUIRE(engine::TweenFacade::isAlive(secondId));
    }

    SECTION("cancelAll stops only tweens belonging to the specified target")
    {
        auto& targetA = scene.createGameObject("TargetA");
        auto& targetB = scene.createGameObject("TargetB");
        targetA.getTransform().setLocalPosition({0.0F, 0.0F});
        targetA.getTransform().setLocalRotation(0.0F);
        targetB.getTransform().setLocalPosition({0.0F, 0.0F});

        const engine::TweenId moveA = engine::TweenFacade::moveTo(targetA, {10.0F, 0.0F}, 2.0F);
        const engine::TweenId rotA = engine::TweenFacade::rotateTo(targetA, 4.0F, 2.0F);
        const engine::TweenId customA = engine::TweenFacade::to<float>(targetA, 0.0F, 10.0F, 2.0F, nullptr);
        const engine::TweenId moveB = engine::TweenFacade::moveTo(targetB, {10.0F, 0.0F}, 2.0F);

        engine::TweenFacade::cancelAll(targetA);

        REQUIRE_FALSE(engine::TweenFacade::isAlive(moveA));
        REQUIRE_FALSE(engine::TweenFacade::isAlive(rotA));
        REQUIRE_FALSE(engine::TweenFacade::isAlive(customA));
        REQUIRE(engine::TweenFacade::isAlive(moveB));

        animationSubsystem.update(2.0F, scene);
        REQUIRE(targetA.getTransform().getLocalPosition().x == Approx(0.0F));
        REQUIRE(targetA.getTransform().getLocalRotation() == Approx(0.0F));
        REQUIRE(targetB.getTransform().getLocalPosition().x == Approx(10.0F));
    }
}
