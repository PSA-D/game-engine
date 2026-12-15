
#include "AudioDemoController.h"
#include "DemoAudioConfig.h"
#include "TweenDemoController.h"
#include "core/Engine.h"
#include "core/EngineConfig.h"
#include "facades/AssetsFacade.h"
#include "facades/AudioFacade.h"
#include "facades/InputFacade.h"
#include "facades/PersistenceFacade.h"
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

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace
{

    constexpr int textureSize{64};

    class PlayerController final : public engine::IKeyListener, public engine::BehaviourScript
    {
    public:
        explicit PlayerController(engine::GameObject& gameObject)
            : BehaviourScript(gameObject)
        {
            engine::InputFacade::addKeyListener(this);
        }

        ~PlayerController() override
        {
            engine::InputFacade::removeKeyListener(this);
        }

        void onUpdate() override
        {
            if (engine::InputFacade::getKey(engine::KeyCode::Left))
                std::cout << "Moving to the left\n";
            if (engine::InputFacade::getKey(engine::KeyCode::Right))
                std::cout << "Moving to the right\n";
            if (engine::InputFacade::getKey(engine::KeyCode::Up))
                std::cout << "Moving up\n";
            if (engine::InputFacade::getKey(engine::KeyCode::Down))
                std::cout << "Moving down\n";

            if (engine::InputFacade::getAction("Jump"))
                std::cout << "Jumping\n";
        }

        void onKeyDown(engine::KeyCode key) override
        {
            if (key == engine::KeyCode::Space)
                std::cout << "Jump started\n";

            if (key == engine::KeyCode::R)
            {
                std::cout << "Remapping Jump to J, ENTER and Middle Mouse Button\n";
                engine::InputFacade::clearBindings("Jump");
                engine::InputFacade::bindAction("Jump", engine::KeyCode::J);
                engine::InputFacade::bindAction("Jump", engine::KeyCode::Enter);
                engine::InputFacade::bindAction("Jump", engine::MouseButton::Middle);
            }

            if (key == engine::KeyCode::P)
            {
                if (auto* animator = getOwner().getComponent<engine::Animator>())
                {
                    animationPaused = !animationPaused;
                    animationPaused ? animator->pause() : animator->resume();
                }
            }

            std::cout << toString(key) << "\n";


        }

        void onKeyUp(engine::KeyCode key) override
        {
            if (key == engine::KeyCode::Space)
                std::cout << "Jump ended\n";

            std::cout << toString(key) << '\n';
        }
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


    class AnimationController final : public engine::IKeyListener, public engine::Component
    {
    public:
        explicit AnimationController(engine::GameObject& gameObject)
            : Component(gameObject)
        {
            engine::InputFacade::addKeyListener(this);
        }

        ~AnimationController() override
        {
            engine::InputFacade::removeKeyListener(this);
        }

        void onKeyDown(engine::KeyCode key) override
        {
            if (auto* animator = getOwner().getComponent<engine::Animator>())
            {
                switch (key)
                {
                case engine::KeyCode::Left:
                    animator->play("WalkLeft");
                    break;
                case engine::KeyCode::Right:
                    animator->play("WalkRight");
                    break;
                case engine::KeyCode::Up:
                    animator->play("WalkUp");
                    break;
                case engine::KeyCode::Down:
                    animator->play("WalkDown");
                    break;
                case engine::KeyCode::P:
                    animationPaused ? animator->resume() : animator->pause();
                    animationPaused = !animationPaused;
                    break;
                default:
                    break;
                }
            }
        }

        void onKeyUp(engine::KeyCode /*key*/) override {}

    private:
        bool animationPaused{false};
    };

    class Counter : public engine::IMouseListener
    {
    public:
        void onMouseButtonUp(engine::MouseButton button) override
        {
            std::cout << toString(button) << '\n';
            counter++;
            std::cout << counter << "\n";
        }

        void onMouseButtonDown(engine::MouseButton /*button*/) override {}
        void onMouseMove(const engine::Vector2& /*position*/) override {}
        void onMouseWheel(float /*scrollDelta*/) override {}

    private:
        int counter{0};
    };

    class SpinBehaviour final : public engine::BehaviourScript
    {
    public:
        explicit SpinBehaviour(engine::GameObject& owner) noexcept
            : BehaviourScript(owner)
        {
        }

        void onUpdate() override
        {
            rotation += 0.01F;
            getOwner().getTransform().setLocalRotation(rotation);
        }

    private:
        float rotation{0.0F};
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

    auto addSprite(engine::Scene& scene,
                   std::string_view name,
                   engine::TextureHandle texture,
                   engine::Vector2 position,
                   engine::Vector2 size,
                   engine::Color tint) -> engine::GameObject&
    {
        engine::GameObject& object = scene.createGameObject(name);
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

        std::cout << "[Demo] Could not load '" << path << "', falling back to empty clip.\n";
        return {};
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

        const engine::TextureHandle texture = engine::AssetsFacade::createTexture(makeDemoTexture());
        engine::Scene& scene = createDemoScene(game, texture);

        engine::Level& level1 = scene.createLevel("Level1");
        engine::Level& level2 = scene.createLevel("Level2");

        engine::Region& region1 = level1.createRegion("Main1");
        engine::Region& region2 = level2.createRegion("Main2");

        level1.activateRegion(region1);
        level2.activateRegion(region2);
        scene.activateLevel(level1);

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

        // Player + controllers
        engine::GameObject& player = region1.createGameObject("Player");
        player.getTransform().setLocalPosition({2.0F, 2.0F});
        player.addComponent<PlayerController>();
        player.addComponent<AnimationController>();

        engine::SpriteDrawParams params;
        params.destRect.size = {137.0F, 137.0F};
        player.addComponent<engine::SpriteRenderer>(engine::TextureHandle{}, params);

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

        auto& audioController = player.addComponent<demo::AudioDemoController>(scene,
                                                                               level1,
                                                                               level2,
                                                                               l1Music,
                                                                               l2Music,
                                                                               l1ExtraMusic,
                                                                               l2ExtraMusic,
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

        // Animator demo
        engine::SpriteDrawParams params;
        params.destRect.size = {137.0F, 137.0F};

        engine::GameObject& animatedPlayer = scene.createGameObject("Player");
        animatedPlayer.getTransform().setLocalPosition({2.0F, 2.0F});
        animatedPlayer.addComponent<AnimationController>();
        animatedPlayer.addComponent<engine::SpriteRenderer>(engine::TextureHandle{}, params);

        auto& animator = animatedPlayer.addComponent<engine::Animator>();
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

        // Tween (Animation) demo
        engine::GameObject& tweenSprite =
            addSprite(scene, "Tween Sprite", texture, {0.0F, -1.6F}, {128.0F, 128.0F}, {130, 255, 160, 255});
        tweenSprite.addComponent<TweenDemoController>();
        std::cout << "Tween demo: press 1 (left), 2 (right), 3 (scale pop), 4 (cancel all).\n";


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
