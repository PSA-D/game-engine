#include "subsystems/assets/AssetManager.h"

#include "AssetTestSupport.h"
#include "facades/Assets.h"
#include "facades/AssetsBinding.h"
#include "subsystems/assets/AnimationClip.h"
#include "subsystems/assets/AudioClipProxy.h"
#include "subsystems/assets/TextureProxy.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

namespace engine::subsystems::assets
{
    namespace
    {
        class ScopedAssetsBinding
        {
        public:
            explicit ScopedAssetsBinding(AssetManager& manager)
            {
                detail::bindAssetsManager(&manager);
            }

            ~ScopedAssetsBinding()
            {
                detail::bindAssetsManager(nullptr);
            }
        };
    } // namespace

    TEST_CASE("AssetManager loads textures lazily, reuses handles, and unloads proxy resources", "[unit][assets]")
    {
        test::TemporaryAssetRoot paths;
        test::writeTestBmp(paths.getAssetRoot() / "textures" / "player.bmp");
        test::TestRenderer renderer;
        test::TestAudioBackend audioBackend;
        AssetManager manager{renderer, audioBackend, paths};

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

    TEST_CASE("Assets facade delegates handle operations to the asset manager", "[unit][assets]")
    {
        test::TemporaryAssetRoot paths;
        test::writeTestBmp(paths.getAssetRoot() / "textures" / "facade.bmp");
        test::TestRenderer renderer;
        test::TestAudioBackend audioBackend;
        AssetManager manager{renderer, audioBackend, paths};
        ScopedAssetsBinding binding{manager};

        const auto handle = Assets::loadTexture("textures/facade.bmp");
        CHECK(Assets::isAlive(handle));
        CHECK(Assets::getPath(handle) == "textures/facade.bmp");

        Assets::unload(handle);
        CHECK(Assets::isAlive(handle));
        Assets::unloadAll();
        CHECK_FALSE(Assets::isAlive(handle));
    }

    TEST_CASE("Assets facade reports when it has not been bound to an engine", "[unit][assets]")
    {
        CHECK_THROWS_AS(Assets::loadTexture("textures/missing.bmp"), std::logic_error);
        CHECK_FALSE(Assets::isAlive(TextureHandle{}));
    }

    TEST_CASE("TextureProxy propagates decode failures and remains retryable", "[unit][assets]")
    {
        test::TemporaryAssetRoot paths;
        test::TestRenderer renderer;
        test::TestAudioBackend audioBackend;
        AssetManager manager{renderer, audioBackend, paths};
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
        test::TestAudioBackend audioBackend;
        AssetManager manager{renderer, audioBackend, paths};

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
        test::TestAudioBackend audioBackend;
        AssetManager manager{renderer, audioBackend, paths};

        CHECK_THROWS_AS(manager.loadTexture("../outside.png"), std::invalid_argument);
        CHECK_THROWS_AS(manager.loadTexture(paths.getAssetRoot().string()), std::invalid_argument);
    }

    TEST_CASE("AudioClipProxy delegates lazy loading to the supplied audio backend", "[unit][assets]")
    {
        test::TemporaryAssetRoot paths;
        test::TestRenderer renderer;
        test::TestAudioBackend audioBackend;
        AssetManager manager{renderer, audioBackend, paths};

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
        test::TestAudioBackend audioBackend;
        AssetManager manager{renderer, audioBackend, paths};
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

    TEST_CASE("AssetManager preload reports loaded textures and audio clips", "[unit][assets]")
    {
        test::TemporaryAssetRoot paths;
        test::writeTestBmp(paths.getAssetRoot() / "sprites" / "sheet.bmp");
        test::TestRenderer renderer;
        test::TestAudioBackend audioBackend;
        AssetManager manager{renderer, audioBackend, paths};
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
        test::TestAudioBackend audioBackend;
        AssetManager manager{renderer, audioBackend, paths};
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
