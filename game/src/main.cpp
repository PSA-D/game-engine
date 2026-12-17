
#include "AudioDemoController.h"
#include "DemoAIOverlay.h"
#include "DemoAudioConfig.h"
#include "DemoEnemies.h"
#include "PlatformerMovement.h"
#include "TweenDemoController.h"
#include "core/Engine.h"
#include "core/EngineConfig.h"
#include "facades/AssetsFacade.h"
#include "facades/AudioFacade.h"
#include "facades/InputFacade.h"
#include "facades/PersistenceFacade.h"
#include "facades/Time.h"
#include "runtime/Animator.h"
#include "runtime/AudioCategory.h"
#include "runtime/AudioSource.h"
#include "runtime/BehaviourScript.h"
#include "runtime/Camera.h"
#include "runtime/GameObject.h"
#include "runtime/Level.h"
#include "runtime/Region.h"
#include "runtime/Scene.h"
#include "runtime/SceneManager.h"
#include "runtime/SpriteRenderer.h"
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace
{

    constexpr int textureSize{64};
    constexpr float groundTop{2.65F};

    class PlayerController final : public engine::BehaviourScript
    {
    public:
        PlayerController(engine::GameObject& gameObject, engine::Vector2 size, std::vector<demo::PlatformBox> platforms)
            : BehaviourScript(gameObject)
            , movement_(gameObject.getTransform().getLocalPosition(), size)
            , platforms_(std::move(platforms))
        {
        }

        void onUpdate() override
        {
            const bool left = engine::InputFacade::getKey(engine::KeyCode::Left) ||
                              engine::InputFacade::getKey(engine::KeyCode::A);
            const bool right = engine::InputFacade::getKey(engine::KeyCode::Right) ||
                               engine::InputFacade::getKey(engine::KeyCode::D);
            const float direction = static_cast<float>(right) - static_cast<float>(left);
            movement_.update(
                engine::Time::getDeltaTime(), direction, engine::InputFacade::getActionDown("Jump"), platforms_);
            getOwner().getTransform().setLocalPosition(movement_.position());

            if (auto* animator = getOwner().getComponent<engine::Animator>())
            {
                if (direction < 0.0F)
                    animator->play("WalkLeft");
                else if (direction > 0.0F)
                    animator->play("WalkRight");
                else
                    animator->pause();
            }
        }

    private:
        demo::PlatformerMovement movement_;
        std::vector<demo::PlatformBox> platforms_;
    };

    class Counter final : public engine::IMouseListener
    {
    public:
        Counter()
        {
            engine::InputFacade::addMouseListener(this);
        }

        ~Counter() override
        {
            engine::InputFacade::removeMouseListener(this);
        }

        void onMouseButtonUp(engine::MouseButton button) override
        {
            std::cout << toString(button) << '\n';
            ++counter;
            std::cout << counter << '\n';
        }

        void onMouseButtonDown(engine::MouseButton /*button*/) override {}
        void onMouseMove(const engine::Vector2& /*position*/) override {}
        void onMouseWheel(float /*scrollDelta*/) override {}

    private:
        int counter{0};
    };

    class Level2PlatformerController final : public engine::BehaviourScript
    {
    public:
        Level2PlatformerController(engine::GameObject& owner,
                                   engine::Vector2 playerSize,
                                   std::vector<demo::PlatformBox> platforms)
            : BehaviourScript(owner)
            , playerSize_(playerSize)
            , platforms_(std::move(platforms))
        {
        }

        void onUpdate() override
        {
            auto& transform = getOwner().getTransform();
            engine::Vector2 pos = transform.getLocalPosition();
            if (engine::InputFacade::getKeyDown(engine::KeyCode::Space))
                pos.y += 0.65F;
            const engine::Vector2 prevPos = pos;

            constexpr float moveSpeed = 0.04F;
            if (engine::InputFacade::getKey(engine::KeyCode::Left))
            {
                pos.x -= moveSpeed;
            }
            if (engine::InputFacade::getKey(engine::KeyCode::Right))
            {
                pos.x += moveSpeed;
            }
            if (engine::InputFacade::getKey(engine::KeyCode::Up))
            {
                pos.y += moveSpeed;
            }
            if (engine::InputFacade::getKey(engine::KeyCode::Down))
            {
                pos.y -= moveSpeed;
            }

            constexpr float pixelsPerUnit = 100.0F;
            const float playerHalfW = (playerSize_.x / pixelsPerUnit) * 0.5F;
            const float playerHalfH = (playerSize_.y / pixelsPerUnit) * 0.5F;
            const float prevBottom = prevPos.y - playerHalfH;
            const float nextBottom = pos.y - playerHalfH;

            if (pos.y < prevPos.y)
            {
                for (const auto& plat : platforms_)
                {
                    const float platHalfW = (plat.size.x / pixelsPerUnit) * 0.5F;
                    const float platHalfH = (plat.size.y / pixelsPerUnit) * 0.5F;
                    const float platTop = plat.center.y + platHalfH;

                    const bool overlapsX = (pos.x + playerHalfW) > (plat.center.x - platHalfW) &&
                                           (pos.x - playerHalfW) < (plat.center.x + platHalfW);
                    const bool crossedTop = prevBottom >= (platTop - 0.02F) && nextBottom <= platTop;

                    if (overlapsX && crossedTop)
                    {
                        pos.y = platTop + playerHalfH;
                        break;
                    }
                }
            }

            transform.setLocalPosition(pos);

        }

    private:
        engine::Vector2 playerSize_;
        std::vector<demo::PlatformBox> platforms_;
    };

    auto makeDemoTexture() -> engine::TextureData
    {
        engine::TextureData image;
        image.width = textureSize;
        image.height = textureSize;
        const std::size_t imageWidth = textureSize;
        image.pixels.resize(imageWidth * imageWidth * 4U);

        constexpr int radius = 29;
        constexpr int outlineRadius = 23;
        const int center = textureSize / 2;

        for (int y = 0; y < textureSize; ++y)
        {
            for (int x = 0; x < textureSize; ++x)
            {
                const int dx = x - center;
                const int dy = y - center;
                const int distanceSquared = (dx * dx) + (dy * dy);
                engine::Color color{0, 0, 0, 0};

                if (distanceSquared <= radius * radius)
                {
                    if (distanceSquared >= outlineRadius * outlineRadius)
                        color = {20, 28, 54, 255};
                    else if (((x / 8) + (y / 8)) % 2 == 0)
                        color = {255, 255, 255, 255};
                    else
                        color = {205, 230, 255, 255};
                }

                const std::size_t pixel = (static_cast<std::size_t>(y) * imageWidth + static_cast<std::size_t>(x)) * 4U;

                image.pixels[pixel] = color.r;
                image.pixels[pixel + 1] = color.g;
                image.pixels[pixel + 2] = color.b;
                image.pixels[pixel + 3] = color.a;
            }
        }

        return image;
    }

    auto makePlatformTexture() -> engine::TextureData
    {
        engine::TextureData image;
        image.width = 1;
        image.height = 1;
        image.pixels = {255, 255, 255, 255};
        return image;
    }

    auto loadPlayerTexture(engine::TextureHandle fallback) -> engine::TextureHandle
    {
        const std::string stevePath{"textures/steve.png"};
        const engine::TextureHandle loaded = engine::AssetsFacade::loadTexture(stevePath);
        if (engine::AssetsFacade::isAlive(loaded))
        {
            return loaded;
        }

        std::cout << "[Demo] Could not load '" << stevePath << "', falling back to demo texture.\n";
        return fallback;
    }

    auto addSpriteToRegion(engine::Region& region,
                           std::string_view name,
                           engine::TextureHandle texture,
                           engine::Vector2 position,
                           engine::Vector2 size,
                           engine::Color tint) -> engine::GameObject&
    {
        engine::GameObject& object = region.createGameObject(name);
        object.getTransform().setLocalPosition(position);

        engine::SpriteDrawParams params;
        params.destRect.size = size;
        params.tint = tint;
        object.addComponent<engine::SpriteRenderer>(texture, params);

        return object;
    }

    auto configureAudioSource(engine::GameObject& object,
                              const char* assetId,
                              engine::AudioCategory category,
                              bool looping,
                              float volume) -> engine::AudioSource&
    {
        auto& source = object.addComponent<engine::AudioSource>();
        source.setAudioClip(demo::resolveClipHandle(assetId));
        source.setCategory(category);
        source.setLooping(looping);
        source.setVolume(volume);

        return source;
    }

    auto loadPlayerAnimationClip(const std::string& path) -> engine::AnimationClipHandle
    {
        const engine::AnimationClipHandle loaded = engine::AssetsFacade::loadAnimationClip(path);
        if (engine::AssetsFacade::isAlive(loaded))
        {
            return loaded;
        }

        throw std::runtime_error("Could not load animation clip: " + path);
    }
} // namespace

auto main() -> int
{
    try
    {
        engine::EngineConfig config;
        config.appName = "Dungeon Crawler";
        config.windowSize = demo::WINDOW_SIZE;
        config.debugBackend = engine::DebugBackend::ImGui;

        engine::Engine game{config};

        std::cout << "Press F3 to show or hide the FPS counter.\n";
        std::cout << "Audio demo: F1/F2 switch levels, 1/2 play sound effects.\n";

        // Demo persistence: award 100 gold every launch.
        auto save = engine::PersistenceFacade::loadGame(demo::SAVE_SLOT).value_or(engine::DataNode::makeObject());
        const auto gold = save.get("gold") ? save.get("gold")->tryInt().value_or(0) : 0;
        save.set("gold", engine::DataNode(gold + 100));
        engine::PersistenceFacade::saveGame(demo::SAVE_SLOT, save);
        std::cout << "Player has " << gold + 100 << " gold.\n";

        engine::SceneManager& sceneManager = game.getSceneManager();
        engine::Scene& scene = sceneManager.createScene("MainScene");

        engine::Level& level1 = scene.createLevel("Level1");
        engine::Level& level2 = scene.createLevel("Level2");

        engine::Region& region1 = level1.createRegion("Main1");
        engine::Region& region2 = level2.createRegion("Main2");

        level1.activateRegion(region1);
        level2.activateRegion(region2);
        scene.activateLevel(level1);

        if (!sceneManager.activateScene(scene))
            throw std::logic_error("Could not activate demo scene");

        // Camera + sprites in region1 (Level 1)
        const engine::TextureHandle texture = engine::AssetsFacade::createTexture(makeDemoTexture());

        engine::GameObject& cameraObject = region1.createGameObject("Demo camera");
        auto& camera = cameraObject.addComponent<engine::Camera>();
        camera.zoom = 100.0F;

        const std::vector<demo::PlatformBox> mainPlatforms{
            {{0.0F, 2.8F}, {12.0F, 0.3F}},
            {{-2.7F, 1.65F}, {1.8F, 0.25F}},
            {{0.0F, 0.65F}, {1.8F, 0.25F}},
            {{2.7F, -0.35F}, {1.8F, 0.25F}},
        };
        const auto platformTexture = engine::AssetsFacade::createTexture(makePlatformTexture());
        for (const auto& platform : mainPlatforms)
        {
            addSpriteToRegion(region1,
                              "Platform",
                              platformTexture,
                              platform.center,
                              {platform.size.x * 100.0F, platform.size.y * 100.0F},
                              {120, 170, 125, 255});
        }

        constexpr engine::Vector2 playerSize{0.9F, 0.9F};
        engine::GameObject& player = region1.createGameObject("Player");
        player.getTransform().setLocalPosition({-4.8F, groundTop - playerSize.y * 0.5F});
        const auto playerSheet = engine::AssetsFacade::loadTexture("spritesheets/player_walking.png");
        if (!engine::AssetsFacade::isAlive(playerSheet))
            throw std::runtime_error("Could not load player spritesheet");
        engine::SpriteDrawParams params;
        params.destRect.size = {playerSize.x * 100.0F, playerSize.y * 100.0F};
        params.sourceRect = {{0.0F, 0.0F}, {137.0F, 137.0F}};
        params.sortingLayer = 1;
        player.addComponent<engine::SpriteRenderer>(playerSheet, params);

        auto& animator = player.addComponent<engine::Animator>();
        for (const auto& [name, file] : {
                 std::pair{"WalkDown", "player_walk_down.json"},
                 std::pair{"WalkLeft", "player_walk_left.json"},
                 std::pair{"WalkRight", "player_walk_right.json"},
                 std::pair{"WalkUp", "player_walk_up.json"},
             })
        {
            animator.addClip(name, loadPlayerAnimationClip(std::string{"animations/"} + file));
        }
        animator.play("WalkDown");
        animator.pause();
        player.addComponent<PlayerController>(playerSize, mainPlatforms);

        auto enemyHandles = demo::createEnemies(game.getAISubsystem(), region1, player, texture);
        region1.createGameObject("AI debug overlay")
            .addComponent<demo::AIOverlay>(game.getAISubsystem(), platformTexture, std::move(enemyHandles));
        std::cout << "Level 1: arrows or A/D to move, space or W to jump. Enemies deal no damage.\n";
        std::cout << "Enemy AI: blue = idle, yellow = patrol, red = chase. State changes appear here.\n";
        std::cout << "F11: toggle AI graph and paths. Paths: enemy 1 pink, 2 cyan, 3 lime.\n";

        // Camera + platforms + player in region2 (Level 2)
        engine::GameObject& level2CameraObject = region2.createGameObject("Level2 camera");
        auto& level2Camera = level2CameraObject.addComponent<engine::Camera>();
        level2Camera.zoom = 100.0F;

        const std::vector<demo::PlatformBox> platforms{
            demo::PlatformBox{{0.0F, -1.2F}, {420.0F, 28.0F}},
            demo::PlatformBox{{-1.8F, -0.4F}, {200.0F, 24.0F}},
            demo::PlatformBox{{1.8F, 0.4F}, {200.0F, 24.0F}},
        };

        addSpriteToRegion(
            region2, "Platform Floor", texture, platforms[0].center, platforms[0].size, {110, 130, 165, 255});
        addSpriteToRegion(
            region2, "Platform Left", texture, platforms[1].center, platforms[1].size, {135, 195, 145, 255});
        addSpriteToRegion(
            region2, "Platform Right", texture, platforms[2].center, platforms[2].size, {215, 175, 110, 255});

        constexpr float pixelsPerUnit = 100.0F;
        const engine::TextureHandle playerTexture = loadPlayerTexture(texture);
        constexpr engine::Vector2 l2PlayerSize{80.0F, 80.0F};
        const float startPlatTop = platforms[1].center.y + ((platforms[1].size.y / pixelsPerUnit) * 0.5F);
        const engine::Vector2 l2PlayerStart{platforms[1].center.x,
                                            startPlatTop + ((l2PlayerSize.y / pixelsPerUnit) * 0.5F)};
        engine::GameObject& l2Player = addSpriteToRegion(
            region2, "Level2 Player", playerTexture, l2PlayerStart, l2PlayerSize, {255, 255, 255, 255});
        l2Player.addComponent<Level2PlatformerController>(l2PlayerSize, platforms);

        // Audio sources across levels, layers, and SFX
        auto& l1Music = configureAudioSource(region1.createGameObject("Level1Soundtrack"),
                                             demo::LEVEL1_MUSIC_ASSET,
                                             engine::AudioCategory::Music,
                                             true,
                                             1.0F);

        auto& l2Music = configureAudioSource(region2.createGameObject("Level2Soundtrack"),
                                             demo::LEVEL2_MUSIC_ASSET,
                                             engine::AudioCategory::Music,
                                             true,
                                             1.0F);

        auto& l1ExtraMusic = configureAudioSource(region1.createGameObject("L1ExtraMusicChannel"),
                                                  demo::EXTRA_MUSIC_ASSET,
                                                  engine::AudioCategory::Music,
                                                  true,
                                                  0.8F);
        auto& l1ContextMusic = configureAudioSource(region1.createGameObject("L1ContextMusicChannel"),
                                                    demo::CONTEXT_EXPLORATION_MUSIC_ASSET,
                                                    engine::AudioCategory::Music,
                                                    true,
                                                    0.85F);

        auto& l1LayerBase = configureAudioSource(region1.createGameObject("L1MusicLayerBase"),
                                                 demo::LAYER_BASE_ASSET,
                                                 engine::AudioCategory::Music,
                                                 true,
                                                 0.8F);

        auto& l1LayerPerc = configureAudioSource(region1.createGameObject("L1MusicLayerPerc"),
                                                 demo::LAYER_PERC_ASSET,
                                                 engine::AudioCategory::Music,
                                                 true,
                                                 0.7F);

        auto& l1LayerSynth = configureAudioSource(region1.createGameObject("L1MusicLayerSynth"),
                                                  demo::LAYER_SYNTH_ASSET,
                                                  engine::AudioCategory::Music,
                                                  true,
                                                  0.7F);

        auto& l1SfxSlash = configureAudioSource(region1.createGameObject("L1SfxSlashChannel"),
                                                demo::SFX_SLASH_ASSET,
                                                engine::AudioCategory::Sfx,
                                                false,
                                                1.0F);

        auto& l1SfxCoin = configureAudioSource(region1.createGameObject("L1SfxCoinChannel"),
                                               demo::SFX_COIN_ASSET,
                                               engine::AudioCategory::Sfx,
                                               false,
                                               1.0F);

        auto& l2ExtraMusic = configureAudioSource(region2.createGameObject("L2ExtraMusicChannel"),
                                                  demo::EXTRA_MUSIC_ASSET,
                                                  engine::AudioCategory::Music,
                                                  true,
                                                  0.8F);
        auto& l2ContextMusic = configureAudioSource(region2.createGameObject("L2ContextMusicChannel"),
                                                    demo::CONTEXT_EXPLORATION_MUSIC_ASSET,
                                                    engine::AudioCategory::Music,
                                                    true,
                                                    0.85F);

        auto& l2LayerBase = configureAudioSource(region2.createGameObject("L2MusicLayerBase"),
                                                 demo::LAYER_BASE_ASSET,
                                                 engine::AudioCategory::Music,
                                                 true,
                                                 0.8F);

        auto& l2LayerPerc = configureAudioSource(region2.createGameObject("L2MusicLayerPerc"),
                                                 demo::LAYER_PERC_ASSET,
                                                 engine::AudioCategory::Music,
                                                 true,
                                                 0.7F);

        auto& l2LayerSynth = configureAudioSource(region2.createGameObject("L2MusicLayerSynth"),
                                                  demo::LAYER_SYNTH_ASSET,
                                                  engine::AudioCategory::Music,
                                                  true,
                                                  0.7F);

        auto& l2SfxSlash = configureAudioSource(region2.createGameObject("L2SfxSlashChannel"),
                                                demo::SFX_SLASH_ASSET,
                                                engine::AudioCategory::Sfx,
                                                false,
                                                1.0F);

        auto& l2SfxCoin = configureAudioSource(region2.createGameObject("L2SfxCoinChannel"),
                                               demo::SFX_COIN_ASSET,
                                               engine::AudioCategory::Sfx,
                                               false,
                                               1.0F);

        engine::AudioFacade::setVolume(engine::AudioCategory::Music, demo::DEFAULT_MUSIC_VOLUME);
        engine::AudioFacade::setVolume(engine::AudioCategory::Sfx, demo::DEFAULT_SFX_VOLUME);

        auto& audioController = player.addComponent<demo::AudioDemoController>(scene,
                                                                               level1,
                                                                               level2,
                                                                               l1Music,
                                                                               l2Music,
                                                                               l1ExtraMusic,
                                                                               l2ExtraMusic,
                                                                               l1ContextMusic,
                                                                               l2ContextMusic,
                                                                               l1LayerBase,
                                                                               l1LayerPerc,
                                                                               l1LayerSynth,
                                                                               l2LayerBase,
                                                                               l2LayerPerc,
                                                                               l2LayerSynth,
                                                                               l1SfxSlash,
                                                                               l1SfxCoin,
                                                                               l2SfxSlash,
                                                                               l2SfxCoin);

        auto counter = std::make_unique<Counter>();

        engine::InputFacade::addKeyListener(&audioController);

        // Action binding
        engine::InputFacade::bindAction("Jump", engine::KeyCode::Space);
        engine::InputFacade::bindAction("Jump", engine::KeyCode::W);
        engine::InputFacade::bindAction("Jump", engine::MouseButton::Left);

        // Tween (Animation) demo
        engine::GameObject& tweenSprite =
            addSpriteToRegion(region1, "Tween Sprite", texture, {0.0F, -1.6F}, {128.0F, 128.0F}, {130, 255, 160, 255});
        tweenSprite.addComponent<TweenDemoController>();
        std::cout << "Tween demo: press F7 (left), F8 (right), F9 (scale pop), F10 (cancel all).\n";

        game.run();

        engine::InputFacade::removeKeyListener(&audioController);
        if (!game.getSceneManager().unloadScene(scene))
        {

            throw std::logic_error("Could not unload rendering demo scene");
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "Fatal: " << e.what() << '\n';
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
