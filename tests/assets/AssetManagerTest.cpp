#include "subsystems/assets/AssetManager.h"

#include "AssetTestSupport.h"
#include "core/Engine.h"
#include "core/EngineConfig.h"
#include "core/facades/AssetsFacadeBinding.h"
#include "facades/AssetsFacade.h"
#include "runtime/Camera.h"
#include "runtime/Level.h"
#include "runtime/Region.h"
#include "runtime/Scene.h"
#include "runtime/SpriteRenderer.h"
#include "subsystems/assets/AnimationClip.h"
#include "subsystems/assets/AudioClipProxy.h"
#include "subsystems/assets/TextureProxy.h"
#include "subsystems/render/RenderSubsystem.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

namespace engine::subsystems::assets
{
    TEST_CASE("AssetManager loads textures lazily, reuses handles, and unloads proxy resources", "[unit][assets]")
    {
        test::TemporaryAssetRoot paths;
        test::writeTestBmp(paths.getAssetRoot() / "textures" / "player.bmp");
        test::TestRenderer renderer;
        test::TestImageLoader imageLoader;
        test::TestAudioBackend audioBackend;
        AssetManager manager{renderer, imageLoader, audioBackend, paths};

        const auto handle = manager.loadTexture("textures/player.bmp");
        const auto sameHandle = manager.loadTexture("textures/./player.bmp");
        REQUIRE(handle == sameHandle);
        CHECK(manager.isAlive(handle));
        CHECK(manager.getPath(handle) == "textures/player.bmp");
        CHECK_FALSE(manager.getTexture(handle).isLoaded());

        CHECK(manager.getTexture(handle).getWidth() == 1);
        CHECK(manager.getTexture(handle).getHeight() == 1);
        CHECK(renderer.createdTextures == 1);
        CHECK(manager.getTexture(handle).isLoaded());

        manager.unload(handle);
        CHECK(manager.isAlive(handle));
        CHECK_FALSE(manager.getTexture(handle).isLoaded());
        static_cast<void>(manager.getTexture(handle).getReal());
        CHECK(renderer.createdTextures == 2);
    }

    TEST_CASE("TextureProxy propagates decode failures and remains retryable", "[unit][assets]")
    {
        test::TemporaryAssetRoot paths;
        test::TestRenderer renderer;
        test::TestImageLoader imageLoader;
        test::TestAudioBackend audioBackend;
        AssetManager manager{renderer, imageLoader, audioBackend, paths};
        const auto handle = manager.loadTexture("textures/missing.png");
        auto& proxy = manager.getTexture(handle);

        CHECK_THROWS_AS(proxy.getReal(), std::runtime_error);
        CHECK_FALSE(proxy.isLoaded());
        CHECK(renderer.createdTextures == 0);
    }

    TEST_CASE("TextureProxy decodes PNG and JPEG assets to renderer textures", "[unit][assets]")
    {
        test::TemporaryAssetRoot paths;
        test::writeTestImage(paths.getAssetRoot() / "textures" / "sample.png");
        test::writeTestImage(paths.getAssetRoot() / "textures" / "sample.jpg");
        test::TestRenderer renderer;
        test::TestImageLoader imageLoader;
        test::TestAudioBackend audioBackend;
        AssetManager manager{renderer, imageLoader, audioBackend, paths};

        const auto png = manager.loadTexture("textures/sample.png");
        const auto jpeg = manager.loadTexture("textures/sample.jpg");

        CHECK(manager.getTexture(png).getWidth() == 2);
        CHECK(manager.getTexture(png).getHeight() == 2);
        CHECK(manager.getTexture(jpeg).getWidth() == 2);
        CHECK(manager.getTexture(jpeg).getHeight() == 2);
        CHECK(renderer.createdTextures == 2);
    }

    TEST_CASE("AssetManager rejects absolute and parent-traversal asset paths", "[unit][assets]")
    {
        test::TemporaryAssetRoot paths;
        test::TestRenderer renderer;
        test::TestImageLoader imageLoader;
        test::TestAudioBackend audioBackend;
        AssetManager manager{renderer, imageLoader, audioBackend, paths};

        CHECK_THROWS_AS(manager.loadTexture("../outside.png"), std::invalid_argument);
        CHECK_THROWS_AS(manager.loadTexture(paths.getAssetRoot().string()), std::invalid_argument);
    }

    TEST_CASE("AudioClipProxy delegates lazy loading to the supplied audio backend", "[unit][assets]")
    {
        test::TemporaryAssetRoot paths;
        test::TestRenderer renderer;
        test::TestImageLoader imageLoader;
        test::TestAudioBackend audioBackend;
        AssetManager manager{renderer, imageLoader, audioBackend, paths};

        const auto handle = manager.loadAudioClip("audio/theme.ogg");
        auto& proxy = manager.getAudioClip(handle);
        CHECK_FALSE(proxy.isLoaded());
        CHECK(audioBackend.loadedClips == 0);
        CHECK(proxy.getDuration() == 1.25F);
        CHECK(proxy.isLoaded());
        CHECK(audioBackend.loadedClips == 1);

        manager.unload(handle);
        CHECK_FALSE(proxy.isLoaded());
        CHECK(manager.isAlive(handle));
    }

    TEST_CASE("AssetManager creates in-memory textures lazily and validates their pixels", "[unit][assets]")
    {
        test::TemporaryAssetRoot paths;
        test::TestRenderer renderer;
        test::TestImageLoader imageLoader;
        test::TestAudioBackend audioBackend;
        AssetManager manager{renderer, imageLoader, audioBackend, paths};

        const auto first = manager.createTexture(TextureData{1, 1, {255, 0, 0, 255}});
        const auto second = manager.createTexture(TextureData{1, 1, {0, 255, 0, 255}});

        CHECK(first != second);
        CHECK_FALSE(manager.getTexture(first).isLoaded());
        CHECK(manager.getTexture(first).getWidth() == 1);
        CHECK(manager.getTexture(first).isLoaded());
        CHECK(renderer.createdTextures == 1);
        manager.unload(first);
        CHECK_FALSE(manager.getTexture(first).isLoaded());
        CHECK(manager.getTexture(first).getWidth() == 1);
        CHECK(renderer.createdTextures == 2);
        CHECK_THROWS_AS(manager.createTexture(TextureData{1, 1, {255, 255, 255}}), std::invalid_argument);
        CHECK_THROWS_AS(manager.loadTexture("<memory>/0"), std::invalid_argument);
    }

    TEST_CASE("AssetManager reports unavailable audio backend clearly", "[unit][assets]")
    {
        test::TemporaryAssetRoot paths;
        test::TestRenderer renderer;
        test::TestImageLoader imageLoader;
        AssetManager manager{renderer, imageLoader, paths};

        CHECK_THROWS_WITH(manager.loadAudioClip("audio/theme.ogg"),
                          "Cannot load audio assets because no audio backend is configured");
    }

    TEST_CASE("AssetsFacade exposes loaded textures without exposing the proxy", "[unit][assets]")
    {
        test::TemporaryAssetRoot paths;
        test::writeTestBmp(paths.getAssetRoot() / "textures" / "facade.bmp");
        test::TestRenderer renderer;
        test::TestImageLoader imageLoader;
        test::TestAudioBackend audioBackend;
        AssetManager manager{renderer, imageLoader, audioBackend, paths};
        bindAssetsFacade(manager);

        const auto handle = AssetsFacade::loadTexture("textures/facade.bmp");
        CHECK(AssetsFacade::isAlive(handle));
        CHECK(AssetsFacade::getPath(handle) == "textures/facade.bmp");

        Scene scene{1, "Asset render"};
        Level& level = scene.createLevel("Level");
        Region& region = level.createRegion("Region");
        level.activateRegion(region);
        scene.activateLevel(level);
        region.createGameObject("Camera").addComponent<Camera>();

        GameObject& sprite = region.createGameObject("Sprite");
        SpriteDrawParams params;
        params.destRect.size = {1.0F, 1.0F};
        sprite.addComponent<SpriteRenderer>(handle, params);

        subsystems::RenderSubsystem renderSubsystem{renderer, manager};
        renderSubsystem.beginFrame();
        renderSubsystem.render(scene);
        REQUIRE(renderer.drawCalls.size() == 1);
        CHECK(renderer.drawCalls.front().texture != nullptr);
        CHECK(renderer.createdTextures == 1);
        renderSubsystem.endFrame();

        AssetsFacade::unloadAll();
        CHECK_FALSE(manager.isAlive(handle));
        unbindAssetsFacade();
    }

    TEST_CASE("EngineImpl binds and unbinds the assets facade", "[integration][assets]")
    {
        EngineConfig config;
        config.platformBackend = PlatformBackend::Headless;
        TextureHandle handle;

        {
            Engine game{config};
            handle = AssetsFacade::loadTexture("missing.png");
            CHECK(AssetsFacade::isAlive(handle));
            CHECK(AssetsFacade::getPath(handle) == "missing.png");
            const auto audioHandle = AssetsFacade::loadAudioClip("unavailable.ogg");
            CHECK(AssetsFacade::isAlive(audioHandle));
        }

        CHECK_THROWS_AS(AssetsFacade::isAlive(handle), std::logic_error);
    }

    TEST_CASE("AssetManager loads animation metadata and creates sprite-sheet frame rectangles", "[unit][assets]")
    {
        test::TemporaryAssetRoot paths;
        test::writeTestBmp(paths.getAssetRoot() / "sprites" / "sheet.bmp");
        std::filesystem::create_directories(paths.getAssetRoot() / "animations");
        std::ofstream metadata(paths.getAssetRoot() / "animations" / "walk.json");
        metadata << R"({
            "name": "Walk",
            "texture": "sprites/sheet.bmp",
            "frameSize": [16, 16],
            "columns": 4,
            "startFrame": 1,
            "frameCount": 3,
            "frameDuration": 0.25,
            "loop": true
        })";
        metadata.close();
        REQUIRE(metadata);

        test::TestRenderer renderer;
        test::TestImageLoader imageLoader;
        test::TestAudioBackend audioBackend;
        AssetManager manager{renderer, imageLoader, audioBackend, paths};
        const auto handle = manager.loadAnimationClip("animations/walk.json");
        const auto& clip = manager.getAnimationClip(handle);

        CHECK(clip.getFrame(0.0F) == 1);
        CHECK(clip.getFrame(0.5F) == 3);
        CHECK(clip.getFrame(0.75F) == 1);
        CHECK(clip.getTexture() == manager.loadTexture("sprites/sheet.bmp"));
        CHECK(clip.getFrameRect(2) == Rect{{32.0F, 0.0F}, {16.0F, 16.0F}});
        CHECK_FALSE(manager.getTexture(clip.getTexture()).isLoaded());
        CHECK(manager.isAlive(handle));

        manager.unload(handle);
        CHECK_FALSE(manager.isAlive(handle));
        CHECK_THROWS_AS(manager.getAnimationClip(handle), std::out_of_range);
    }

    TEST_CASE("AssetManager loads animation cell spacing and crop offsets", "[unit][assets]")
    {
        test::TemporaryAssetRoot paths;
        test::writeTestBmp(paths.getAssetRoot() / "sprites" / "sheet.bmp");
        std::filesystem::create_directories(paths.getAssetRoot() / "animations");
        std::ofstream metadata(paths.getAssetRoot() / "animations" / "cropped.json");
        metadata << R"({
            "name": "Cropped",
            "texture": "sprites/sheet.bmp",
            "frameSize": [16, 16],
            "cellSize": [20, 20],
            "cropOffset": [2, 3],
            "columns": 4,
            "startFrame": 0,
            "frameCount": 8,
            "frameDuration": 0.25,
            "loop": true
        })";
        metadata.close();
        REQUIRE(metadata);

        test::TestRenderer renderer;
        test::TestImageLoader imageLoader;
        test::TestAudioBackend audioBackend;
        AssetManager manager{renderer, imageLoader, audioBackend, paths};
        const auto handle = manager.loadAnimationClip("animations/cropped.json");
        const auto& clip = manager.getAnimationClip(handle);

        CHECK(clip.getFrameRect(3) == Rect{{62.0F, 3.0F}, {16.0F, 16.0F}});
        CHECK(clip.getFrameRect(6) == Rect{{42.0F, 23.0F}, {16.0F, 16.0F}});
    }

    TEST_CASE("AssetManager rejects malformed and out-of-cell crop metadata", "[unit][assets]")
    {
        test::TemporaryAssetRoot paths;
        const auto animationRoot = paths.getAssetRoot() / "animations";
        std::filesystem::create_directories(animationRoot);

        std::ofstream invalidCrop(animationRoot / "invalid-crop.json");
        invalidCrop << R"({
            "name": "InvalidCrop",
            "texture": "sprites/sheet.bmp",
            "frameSize": [16, 16],
            "cellSize": [20, 20],
            "cropOffset": [5, 0],
            "columns": 4,
            "startFrame": 0,
            "frameCount": 1,
            "frameDuration": 0.25,
            "loop": true
        })";
        invalidCrop.close();
        REQUIRE(invalidCrop);

        std::ofstream malformedCellSize(animationRoot / "malformed-cell-size.json");
        malformedCellSize << R"({
            "name": "MalformedCellSize",
            "texture": "sprites/sheet.bmp",
            "frameSize": [16, 16],
            "cellSize": [20],
            "columns": 4,
            "startFrame": 0,
            "frameCount": 1,
            "frameDuration": 0.25,
            "loop": true
        })";
        malformedCellSize.close();
        REQUIRE(malformedCellSize);

        test::TestRenderer renderer;
        test::TestImageLoader imageLoader;
        test::TestAudioBackend audioBackend;
        AssetManager manager{renderer, imageLoader, audioBackend, paths};

        CHECK_THROWS_AS(manager.loadAnimationClip("animations/invalid-crop.json"), std::invalid_argument);
        CHECK_THROWS_AS(manager.loadAnimationClip("animations/malformed-cell-size.json"), std::invalid_argument);
    }

    TEST_CASE("AssetManager preload reports loaded textures and audio clips", "[unit][assets]")
    {
        test::TemporaryAssetRoot paths;
        test::writeTestBmp(paths.getAssetRoot() / "sprites" / "sheet.bmp");
        test::TestRenderer renderer;
        test::TestImageLoader imageLoader;
        test::TestAudioBackend audioBackend;
        AssetManager manager{renderer, imageLoader, audioBackend, paths};
        const auto texture = manager.loadTexture("sprites/sheet.bmp");
        const auto audio = manager.loadAudioClip("audio/music.ogg");
        std::size_t callbacks = 0;
        std::size_t reportedLoaded = 0;
        std::size_t reportedTotal = 0;

        manager.preloadAll(
            [&](std::size_t loaded, std::size_t total)
            {
                ++callbacks;
                reportedLoaded = loaded;
                reportedTotal = total;
            });

        CHECK(callbacks == 2);
        CHECK(reportedLoaded == 2);
        CHECK(reportedTotal == 2);
        CHECK(manager.getTexture(texture).isLoaded());
        CHECK(manager.getAudioClip(audio).isLoaded());
    }

    TEST_CASE("AssetManager unloadAll invalidates handles and unloads dependencies", "[unit][assets]")
    {
        test::TemporaryAssetRoot paths;
        test::writeTestBmp(paths.getAssetRoot() / "sprites" / "sheet.bmp");
        test::TestRenderer renderer;
        test::TestImageLoader imageLoader;
        test::TestAudioBackend audioBackend;
        AssetManager manager{renderer, imageLoader, audioBackend, paths};
        const auto texture = manager.loadTexture("sprites/sheet.bmp");
        const auto audio = manager.loadAudioClip("audio/music.ogg");
        CHECK(manager.getTexture(texture).getWidth() == 1);
        static_cast<void>(manager.getAudioClip(audio).getDuration());

        manager.unloadAll();

        CHECK_FALSE(manager.isAlive(texture));
        CHECK_FALSE(manager.isAlive(audio));
        CHECK_THROWS_AS(manager.getTexture(texture), std::out_of_range);
        CHECK_THROWS_AS(manager.getAudioClip(audio), std::out_of_range);
    }
} // namespace engine::subsystems::assets
