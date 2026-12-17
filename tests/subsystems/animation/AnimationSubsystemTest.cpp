#include "subsystems/animation/AnimationSubsystem.h"

#include "facades/AssetsFacade.h"
#include "platform/IImageLoader.h"
#include "platform/IPlatformPaths.h"
#include "platform/IRenderer.h"
#include "runtime/Animator.h"
#include "runtime/GameObject.h"
#include "runtime/Level.h"
#include "runtime/Region.h"
#include "runtime/Scene.h"
#include "runtime/SceneManager.h"
#include "runtime/SpriteRenderer.h"
#include "subsystems/animation/ITween.h"
#include "subsystems/animation/TweenHandle.h"
#include "subsystems/assets/AnimationClip.h"
#include "subsystems/assets/AssetManager.h"
#include "subsystems/assets/SpriteSheet.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

using Catch::Approx;
using engine::AnimationClipHandle;
using engine::Animator;
using engine::Color;
using engine::DrawParams;
using engine::GameObject;
using engine::ImageData;
using engine::Level;
using engine::PlaybackState;
using engine::Rect;
using engine::Region;
using engine::Scene;
using engine::SpriteRenderer;
using engine::TextureHandle;
using engine::Vector2;
using engine::platform::IImageLoader;
using engine::platform::IPlatformPaths;
using engine::platform::IRenderer;
using engine::platform::ITexture;
using engine::platform::NativeHandles;
using engine::subsystems::AnimationSubsystem;
using engine::subsystems::ITween;
using engine::subsystems::TweenHandle;
using engine::subsystems::assets::AnimationClip;
using engine::subsystems::assets::AssetManager;
using engine::subsystems::assets::SpriteSheet;

namespace
{
    class StubTexture final : public ITexture
    {
    public:
        [[nodiscard]] int getWidth() const noexcept override
        {
            return 64;
        }
        [[nodiscard]] int getHeight() const noexcept override
        {
            return 64;
        }
    };

    class StubRenderer final : public IRenderer
    {
    public:
        void clear(const Color&) override {}
        void drawTexture(const ITexture&, const DrawParams&) override {}
        void drawRect(const Rect&, const Color&, bool) override {}
        void present() override {}
        std::unique_ptr<ITexture> createTexture(const ImageData&) override
        {
            return std::make_unique<StubTexture>();
        }
        [[nodiscard]] Vector2 getOutputSize() const override
        {
            return {800.0F, 600.0F};
        }
        [[nodiscard]] NativeHandles getNativeHandles() const noexcept override
        {
            return {};
        }
    };

    class StubImageLoader final : public IImageLoader
    {
    public:
        [[nodiscard]] ImageData loadImage(const std::string&) const override
        {
            return {};
        }
    };

    class StubPlatformPaths final : public IPlatformPaths
    {
    public:
        StubPlatformPaths()
            : root(std::filesystem::temp_directory_path() / "engine_anim_subsystem_tests")
        {
            std::filesystem::create_directories(root);
        }

        ~StubPlatformPaths() override
        {
            std::error_code ec;
            std::filesystem::remove_all(root, ec);
        }

        [[nodiscard]] std::filesystem::path getAssetRoot() const override
        {
            return root;
        }
        [[nodiscard]] std::filesystem::path getUserDataPath() const override
        {
            return root;
        }

    private:
        std::filesystem::path root;
    };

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

        engine::subsystems::TweenChannel getChannel() const noexcept override
        {
            return engine::subsystems::TweenChannel::None;
        }

    private:
        const GameObject* target;
        int finishAfterUpdates;
        int updates{0};
        int* updateCount;
    };

    struct SubsystemFixture
    {
        StubRenderer renderer;
        StubImageLoader imageLoader;
        StubPlatformPaths paths;
        AssetManager assets{renderer, imageLoader, paths};
        AnimationSubsystem subsystem{assets};
        engine::EventBus eventBus{};
        engine::SceneManager sceneManager{eventBus};
        Scene& scene;
        Region* region{nullptr};

        SubsystemFixture()
            : scene(sceneManager.createScene("TestScene"))
        {
            Level& level = scene.createLevel("Level1");
            scene.activateLevel(level);
            Region& createdRegion = level.createRegion("Region1");
            level.activateRegion(createdRegion);
            region = &createdRegion;
        }

        void writeClipJson(const std::string& relativePath, bool loop) const
        {
            const std::filesystem::path fullPath = paths.getAssetRoot() / relativePath;
            std::ofstream out{fullPath};
            out << R"({
                "name": "TestClip",
                "texture": "spritesheet.png",
                "frameSize": [32, 32],
                "columns": 2,
                "startFrame": 0,
                "frameCount": 2,
                "frameDuration": 0.1,
                "loop": )"
                << (loop ? "true" : "false") << "\n}";
        }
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

    GameObject& targetA = fx.region->createGameObject("TargetA");
    GameObject& targetB = fx.region->createGameObject("TargetB");

    int updatesA = 0;
    int updatesB = 0;

    (void)fx.subsystem.addTween(std::make_unique<StubTween>(&targetA, 10, &updatesA));
    (void)fx.subsystem.addTween(std::make_unique<StubTween>(&targetB, 10, &updatesB));

    fx.subsystem.removeTweensOf(targetA);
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

TEST_CASE(
    "AnimationSubsystem::update advances playing animators, updates SpriteRenderer, and finishes non-looping clips",
    "[animation][subsystem]")
{
    SubsystemFixture fx;

    engine::TextureData initialTexData;
    initialTexData.width = 32;
    initialTexData.height = 32;
    initialTexData.pixels.resize(32U * 32U * 4U, 255U);
    const TextureHandle initialTexture = fx.assets.createTexture(initialTexData);

    // 2 frames of 32x32, 0.1s each -> total duration 0.2s, non-looping
    fx.writeClipJson("attack.json", false);
    const AnimationClipHandle clipHandle = fx.assets.loadAnimationClip("attack.json");
    const TextureHandle clipTexture = fx.assets.getAnimationClip(clipHandle).getTexture();

    // Active object with Animator + SpriteRenderer
    GameObject& hero = fx.region->createGameObject("Hero");
    auto& sprite = hero.addComponent<SpriteRenderer>(initialTexture);
    auto& animator = hero.addComponent<Animator>();
    animator.addClip("Attack", clipHandle);
    animator.play("Attack");

    // Paused animator should be skipped
    GameObject& pausedObj = fx.region->createGameObject("Paused");
    auto& pausedAnimator = pausedObj.addComponent<Animator>();
    pausedAnimator.addClip("Attack", clipHandle);
    pausedAnimator.play("Attack");
    pausedAnimator.pause();

    // Stopped animator should be skipped
    GameObject& stoppedObj = fx.region->createGameObject("Stopped");
    auto& stoppedAnimator = stoppedObj.addComponent<Animator>();
    stoppedAnimator.addClip("Attack", clipHandle);

    // Animator without SpriteRenderer should advance safely
    GameObject& noSpriteObj = fx.region->createGameObject("NoSprite");
    auto& noSpriteAnimator = noSpriteObj.addComponent<Animator>();
    noSpriteAnimator.addClip("Attack", clipHandle);
    noSpriteAnimator.play("Attack");

    // Tick 1: advance to 0.12s -> frame 1 (x = 32, y = 0), texture swapped to clipTexture
    fx.subsystem.update(0.12F, fx.scene);

    Rect sourceRect = sprite.getDrawParams().sourceRect;
    CHECK(animator.getPlaybackState() == PlaybackState::Playing);
    CHECK(animator.getElapsedTime() == Approx(0.12F));
    CHECK(sprite.getTextureHandle() == clipTexture);
    CHECK(sourceRect.position.x == Approx(32.0F));
    CHECK(sourceRect.position.y == Approx(0.0F));
    CHECK(sourceRect.size.x == Approx(32.0F));
    CHECK(sourceRect.size.y == Approx(32.0F));

    CHECK(pausedAnimator.getElapsedTime() == Approx(0.0F));
    CHECK(stoppedAnimator.getElapsedTime() == Approx(0.0F));
    CHECK(noSpriteAnimator.getElapsedTime() == Approx(0.12F));

    // Tick 2: advance another 0.10s (total 0.22s >= 0.20s) -> transitions to Finished on final frame
    fx.subsystem.update(0.10F, fx.scene);

    CHECK(animator.getPlaybackState() == PlaybackState::Finished);
    CHECK(sprite.getDrawParams().sourceRect.position.x == Approx(32.0F));
    CHECK(noSpriteAnimator.getPlaybackState() == PlaybackState::Finished);
}

TEST_CASE("AnimationSubsystem::update wraps looping clips and ticks active tweens in the same frame",
          "[animation][subsystem]")
{
    SubsystemFixture fx;

    engine::TextureData initialTexData;
    initialTexData.width = 32;
    initialTexData.height = 32;
    initialTexData.pixels.resize(32U * 32U * 4U, 255U);
    const TextureHandle initialTexture = fx.assets.createTexture(initialTexData);

    // 2 frames of 32x32, 0.1s each -> 0.2s loop period
    fx.writeClipJson("walk.json", true);
    const AnimationClipHandle loopClip = fx.assets.loadAnimationClip("walk.json");

    GameObject& runner = fx.region->createGameObject("Runner");
    auto& sprite = runner.addComponent<SpriteRenderer>(initialTexture);
    auto& animator = runner.addComponent<Animator>();
    animator.addClip("Walk", loopClip);
    animator.play("Walk");

    int tweenUpdates = 0;
    (void)fx.subsystem.addTween(std::make_unique<StubTween>(&runner, 3, &tweenUpdates));

    // Advance 0.25s -> wraps past 0.20s into frame 0 (0.05s into second cycle) and stays Playing
    fx.subsystem.update(0.25F, fx.scene);

    CHECK(animator.getPlaybackState() == PlaybackState::Playing);
    CHECK(sprite.getDrawParams().sourceRect.position.x == Approx(0.0F));
    CHECK(tweenUpdates == 1);
}
