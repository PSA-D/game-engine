#include "subsystems/render/RenderSubsystem.h"

#include "platform/IImageLoader.h"
#include "platform/IPlatformPaths.h"
#include "platform/ImageData.h"
#include "runtime/Camera.h"
#include "runtime/Level.h"
#include "runtime/Region.h"
#include "runtime/Scene.h"
#include "runtime/SpriteRenderer.h"
#include "subsystems/assets/AssetManager.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <stdexcept>
#include <vector>

namespace
{
    class TestImageLoader final : public engine::platform::IImageLoader
    {
    public:
        [[nodiscard]] engine::ImageData loadImage(const std::string&) const override
        {
            throw std::runtime_error("File image loading is not used by this test");
        }
    };

    class TestPaths final : public engine::platform::IPlatformPaths
    {
    public:
        [[nodiscard]] std::filesystem::path getAssetRoot() const override
        {
            return {};
        }

        [[nodiscard]] std::filesystem::path getUserDataPath() const override
        {
            return {};
        }
    };

    class TestTexture final : public engine::platform::ITexture
    {
    public:
        int getWidth() const noexcept override
        {
            return 1;
        }

        int getHeight() const noexcept override
        {
            return 1;
        }
    };

    class FakeRenderer final : public engine::platform::IRenderer
    {
    public:
        struct DrawCall
        {
            const engine::platform::ITexture* texture;
            engine::DrawParams params;
        };

        void clear(const engine::Color& color) override
        {
            clearColors.push_back(color);
        }

        void drawTexture(const engine::platform::ITexture& texture, const engine::DrawParams& params) override
        {
            drawCalls.push_back({&texture, params});
        }

        void drawRect(const engine::Rect& rect, const engine::Color& color, bool filled) override
        {
            static_cast<void>(rect);
            static_cast<void>(color);
            static_cast<void>(filled);
        }

        void present() override
        {
            ++presentCount;
        }

        std::unique_ptr<engine::platform::ITexture> createTexture(const engine::ImageData& data) override
        {
            static_cast<void>(data);
            return std::make_unique<TestTexture>();
        }

        [[nodiscard]] engine::Vector2 getOutputSize() const override
        {
            return outputSize;
        }

        [[nodiscard]] engine::platform::NativeHandles getNativeHandles() const noexcept override
        {
            return {};
        }

        engine::Vector2 outputSize{200.0F, 100.0F};
        std::vector<engine::Color> clearColors;
        std::vector<DrawCall> drawCalls;
        int presentCount{0};
    };

    auto makeItem(const engine::platform::ITexture& texture, const engine::Vector2& position)
        -> engine::subsystems::RenderItem
    {
        engine::subsystems::RenderItem item;
        item.texture = &texture;
        item.position = position;
        item.size = {10.0F, 10.0F};
        item.pivot = {0.0F, 0.0F};
        return item;
    }
} // namespace

TEST_CASE("RenderSubsystem transforms world coordinates through viewport and zoom", "[render][subsystem]")
{
    FakeRenderer renderer;
    TestPaths paths;
    TestImageLoader imageLoader;
    engine::subsystems::assets::AssetManager assets{renderer, imageLoader, paths};
    engine::subsystems::RenderSubsystem subsystem(renderer, assets);
    TestTexture texture;

    const engine::Color clearColor{12, 34, 56, 255};
    subsystem.setClearColor(clearColor);
    subsystem.beginFrame();

    engine::subsystems::CameraView camera;
    camera.position = {10.0F, 20.0F};
    camera.zoom = 2.0F;
    camera.viewport = {{0.25F, 0.2F}, {0.5F, 0.5F}};
    subsystem.submitCamera(camera);
    subsystem.submit(makeItem(texture, {12.0F, 20.0F}));
    subsystem.submit(makeItem(texture, {1000.0F, 20.0F}));

    subsystem.render();

    REQUIRE(renderer.clearColors.size() == 1);
    CHECK(renderer.clearColors[0].r == clearColor.r);
    CHECK(renderer.clearColors[0].g == clearColor.g);
    CHECK(renderer.clearColors[0].b == clearColor.b);
    CHECK(renderer.clearColors[0].a == clearColor.a);
    REQUIRE(renderer.drawCalls.size() == 1);
    CHECK((renderer.drawCalls[0].params.destRect.position == engine::Vector2{104.0F, 45.0F}));
    CHECK((renderer.drawCalls[0].params.destRect.size == engine::Vector2{20.0F, 20.0F}));

    subsystem.endFrame();
    CHECK(renderer.presentCount == 1);
}

TEST_CASE("RenderSubsystem renders cameras in priority order", "[render][subsystem]")
{
    FakeRenderer renderer;
    renderer.outputSize = {100.0F, 100.0F};
    TestPaths paths;
    TestImageLoader imageLoader;
    engine::subsystems::assets::AssetManager assets{renderer, imageLoader, paths};
    engine::subsystems::RenderSubsystem subsystem(renderer, assets);
    TestTexture texture;

    subsystem.beginFrame();
    subsystem.submit(makeItem(texture, {0.0F, 0.0F}));

    engine::subsystems::CameraView laterCamera;
    laterCamera.position = {20.0F, 0.0F};
    laterCamera.priority = 10;
    subsystem.submitCamera(laterCamera);

    engine::subsystems::CameraView earlierCamera;
    earlierCamera.priority = 0;
    subsystem.submitCamera(earlierCamera);

    subsystem.render();

    REQUIRE(renderer.drawCalls.size() == 2);
    CHECK(renderer.drawCalls[0].params.destRect.position.x == 50.0F);
    CHECK(renderer.drawCalls[1].params.destRect.position.x == 30.0F);
    subsystem.endFrame();
}

TEST_CASE("RenderSubsystem collects cameras and sprites from a Scene", "[render][subsystem]")
{
    FakeRenderer renderer;
    renderer.outputSize = {100.0F, 100.0F};
    TestPaths paths;
    TestImageLoader imageLoader;
    engine::subsystems::assets::AssetManager assets{renderer, imageLoader, paths};
    engine::subsystems::RenderSubsystem subsystem(renderer, assets);
    const engine::TextureHandle texture =
        assets.createTexture(engine::TextureData{1, 1, std::vector<std::uint8_t>(4, 255)});
    engine::Scene scene{1, "Main"};
    engine::Level& level = scene.createLevel("Level");
    engine::Region& region = level.createRegion("Region");
    level.activateRegion(region);
    scene.activateLevel(level);

    engine::GameObject& cameraObject = region.createGameObject("Camera");
    auto& camera = cameraObject.addComponent<engine::Camera>();
    camera.priority = 2;
    camera.zoom = 100.0F;

    engine::GameObject& spriteObject = region.createGameObject("Sprite");
    engine::SpriteDrawParams params;
    params.destRect.position = {10.0F, 10.0F};
    params.destRect.size = {20.0F, 20.0F};
    params.sourceRect = {{1.0F, 2.0F}, {8.0F, 9.0F}};
    params.flipX = true;
    params.flipY = true;
    params.tint = {12, 34, 56, 78};
    params.sortingLayer = 3;
    params.orderInLayer = 7;
    params.pixelsPerUnit = 100.0F;
    spriteObject.addComponent<engine::SpriteRenderer>(texture, params);
    spriteObject.getTransform().setLocalScale({2.0F, 1.5F});
    engine::GameObject& backSpriteObject = region.createGameObject("Back sprite");
    engine::SpriteDrawParams backParams;
    backParams.destRect.size = {20.0F, 20.0F};
    backParams.pixelsPerUnit = 100.0F;
    backParams.sortingLayer = 1;
    backParams.tint = {1, 2, 3, 4};
    backSpriteObject.addComponent<engine::SpriteRenderer>(texture, backParams);

    subsystem.beginFrame();
    subsystem.render(scene);

    REQUIRE(renderer.drawCalls.size() == 2);
    CHECK(renderer.drawCalls[0].params.tint.r == 1);
    CHECK(renderer.drawCalls[1].params.destRect.position.x == 50.0F);
    CHECK(renderer.drawCalls[1].params.destRect.position.y == 50.0F);
    CHECK(renderer.drawCalls[1].params.destRect.size.x == Catch::Approx(40.0F));
    CHECK(renderer.drawCalls[1].params.destRect.size.y == Catch::Approx(30.0F));
    CHECK(renderer.drawCalls[1].params.sourceRect == params.sourceRect);
    CHECK(renderer.drawCalls[1].params.flipX);
    CHECK(renderer.drawCalls[1].params.flipY);
    CHECK(renderer.drawCalls[1].params.tint.r == 12);
    CHECK(renderer.drawCalls[1].params.tint.g == 34);
    CHECK(renderer.drawCalls[1].params.tint.b == 56);
    CHECK(renderer.drawCalls[1].params.tint.a == 78);
    subsystem.endFrame();
}

TEST_CASE("RenderSubsystem clears submitted items and cameras at endFrame", "[render][subsystem]")
{
    FakeRenderer renderer;
    renderer.outputSize = {100.0F, 100.0F};
    TestPaths paths;
    TestImageLoader imageLoader;
    engine::subsystems::assets::AssetManager assets{renderer, imageLoader, paths};
    engine::subsystems::RenderSubsystem subsystem(renderer, assets);
    TestTexture texture;
    engine::subsystems::CameraView camera;

    subsystem.beginFrame();
    subsystem.submit(makeItem(texture, {0.0F, 0.0F}));
    subsystem.submitCamera(camera);
    subsystem.render();
    subsystem.endFrame();

    subsystem.render();
    CHECK(renderer.drawCalls.size() == 1);

    subsystem.beginFrame();
    subsystem.render();
    subsystem.endFrame();

    CHECK(renderer.drawCalls.size() == 1);
    CHECK(renderer.presentCount == 2);
}

TEST_CASE("RenderSubsystem keeps the current queue unchanged if scene collection throws", "[render][subsystem]")
{
    FakeRenderer renderer;
    TestPaths paths;
    TestImageLoader imageLoader;
    engine::subsystems::assets::AssetManager assets{renderer, imageLoader, paths};
    engine::subsystems::RenderSubsystem subsystem(renderer, assets);
    TestTexture texture;

    engine::Scene scene{1, "Invalid texture"};
    engine::Level& level = scene.createLevel("Level");
    engine::Region& region = level.createRegion("Region");
    level.activateRegion(region);
    scene.activateLevel(level);
    region.createGameObject("Camera").addComponent<engine::Camera>();
    region.createGameObject("Sprite").addComponent<engine::SpriteRenderer>(engine::TextureHandle{});

    subsystem.beginFrame();
    subsystem.submit(makeItem(texture, {}));
    subsystem.submitCamera({});
    CHECK_THROWS_AS(subsystem.render(scene), std::out_of_range);

    subsystem.render();
    REQUIRE(renderer.drawCalls.size() == 1);
}
