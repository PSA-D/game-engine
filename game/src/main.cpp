#include "core/Engine.h"
#include "core/EngineConfig.h"
#include "facades/AssetsFacade.h"
#include "facades/InputFacade.h"
#include "facades/PersistenceFacade.h"
#include "facades/Time.h"
#include "runtime/BehaviourScript.h"
#include "runtime/Camera.h"
#include "runtime/GameObject.h"
#include "runtime/Level.h"
#include "runtime/Region.h"
#include "runtime/Scene.h"
#include "runtime/SceneManager.h"
#include "runtime/SpriteRenderer.h"
#include "subsystems/ai/AISubsystem.h"
#include "subsystems/ai/AiAgent.h"
#include "subsystems/ai/FollowTarget.h"
#include "subsystems/ai/NavGraph.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace
{
    constexpr engine::Size windowSize{1280, 720};
    constexpr const char* SAVE_SLOT = "demo";
    constexpr int textureSize{64};

    // Demo Input
    class PlayerController : public engine::IKeyListener, public engine::BehaviourScript
    {
    public:
        explicit PlayerController(engine::GameObject& gameObject)
            : BehaviourScript(gameObject)
        {
        }

        ~PlayerController() override
        {
            engine::InputFacade::removeKeyListener(this);
        }

        void onUpdate() override
        {
            if (engine::InputFacade::getKey(engine::KeyCode::Left))
                std::cout << "Moving to the left" << "\n";
            if (engine::InputFacade::getKey(engine::KeyCode::Right))
                std::cout << "Moving to the right" << "\n";
            if (engine::InputFacade::getKey(engine::KeyCode::Up))
                std::cout << "Moving up" << "\n";
            if (engine::InputFacade::getKey(engine::KeyCode::Down))
                std::cout << "Moving down" << "\n";

            if (engine::InputFacade::getAction("Jump"))
                std::cout << "Jumping" << "\n";
        }

        void onKeyDown(engine::KeyCode key) override
        {
            if (key == engine::KeyCode::Space)
                std::cout << "Jump started" << "\n";

            if (key == engine::KeyCode::R)
            {
                std::cout << "Remapping Jump to J, ENTER and Middle Mouse Button" << "\n";
                engine::InputFacade::clearBindings("Jump");
                engine::InputFacade::bindAction("Jump", engine::KeyCode::J);
                engine::InputFacade::bindAction("Jump", engine::KeyCode::Enter);
                engine::InputFacade::bindAction("Jump", engine::MouseButton::Middle);
            }

            std::cout << toString(key) << "\n";
        }
        void onKeyUp(engine::KeyCode key) override
        {
            if (key == engine::KeyCode::Space)
                std::cout << "Jump ended" << "\n";

            std::cout << toString(key) << "\n";
        }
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

    class TargetMotionBehaviour final : public engine::BehaviourScript
    {
    public:
        explicit TargetMotionBehaviour(engine::GameObject& owner) noexcept
            : BehaviourScript(owner)
        {
        }

        void onUpdate() override
        {
            elapsed += engine::Time::getDeltaTime(engine::TimeChannel::AI);
            engine::Vector2 position = getOwner().getTransform().getLocalPosition();
            position.x = std::sin(elapsed * 0.6F) * 3.0F;
            getOwner().getTransform().setLocalPosition(position);
        }

    private:
        float elapsed{0.0F};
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
                    {
                        color = {20, 28, 54, 255};
                    }
                    else if (((x / 8) + (y / 8)) % 2 == 0)
                    {
                        color = {255, 255, 255, 255};
                    }
                    else
                    {
                        color = {205, 230, 255, 255};
                    }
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

    void buildNavigationGraph(engine::subsystems::AISubsystem& ai)
    {
        using engine::subsystems::ObstacleShape;

        auto& graph = ai.getNavGraph();
        static_cast<void>(ai.addObstacle({0.0F, 0.0F}, ObstacleShape::Circle, 1.0F));

        constexpr int minX{-5};
        constexpr int maxX{5};
        constexpr int minY{-3};
        constexpr int maxY{3};
        constexpr int width{maxX - minX + 1};
        std::array<std::array<std::uint32_t, width>, maxY - minY + 1> nodes{};

        for (int y = minY; y <= maxY; ++y)
        {
            for (int x = minX; x <= maxX; ++x)
            {
                nodes[static_cast<std::size_t>(y - minY)][static_cast<std::size_t>(x - minX)] =
                    graph.addNode({static_cast<float>(x), static_cast<float>(y)});
            }
        }

        for (int y = minY; y <= maxY; ++y)
        {
            for (int x = minX; x <= maxX; ++x)
            {
                const auto node = nodes[static_cast<std::size_t>(y - minY)][static_cast<std::size_t>(x - minX)];
                if (x < maxX &&
                    !graph.addEdge(node,
                                   nodes[static_cast<std::size_t>(y - minY)][static_cast<std::size_t>(x + 1 - minX)],
                                   1.0F,
                                   true))
                    throw std::logic_error("Could not connect horizontal navigation nodes");
                if (y < maxY &&
                    !graph.addEdge(node,
                                   nodes[static_cast<std::size_t>(y + 1 - minY)][static_cast<std::size_t>(x - minX)],
                                   1.0F,
                                   true))
                    throw std::logic_error("Could not connect vertical navigation nodes");
            }
        }
    }

    auto createDemoScene(engine::Engine& game, engine::TextureHandle texture) -> engine::Scene&
    {
        using engine::subsystems::AgentBehavior;
        using engine::subsystems::AgentDesc;
        using engine::subsystems::AISubsystem;
        using engine::subsystems::AiAgent;
        using engine::subsystems::FollowTarget;

        AISubsystem& ai = game.getAISubsystem();
        buildNavigationGraph(ai);

        engine::SceneManager& sceneManager = game.getSceneManager();
        engine::Scene& scene = sceneManager.createScene("Rendering demo");
        engine::Level& level = scene.createLevel("Demo level");
        scene.activateLevel(level);
        engine::Region& region = level.createRegion("Demo region");
        level.activateRegion(region);
        if (!sceneManager.activateScene(scene))
        {
            throw std::logic_error("Could not activate rendering demo scene");
        }

        engine::GameObject& cameraObject = scene.createGameObject("Demo camera");
        auto& camera = cameraObject.addComponent<engine::Camera>();
        camera.zoom = 100.0F;

        engine::GameObject& player =
            addSprite(scene, "Moving Target", texture, {0.0F, 2.5F}, {100.0F, 100.0F}, {90, 210, 255, 255});
        player.addComponent<SpinBehaviour>();
        player.addComponent<TargetMotionBehaviour>();

        addSprite(scene, "Navigation Obstacle", texture, {0.0F, 0.0F}, {220.0F, 220.0F}, {210, 70, 70, 255});

        engine::GameObject& chaser =
            addSprite(scene, "Chase Agent", texture, {-4.0F, -2.0F}, {86.0F, 86.0F}, {255, 125, 90, 255});
        AgentDesc chaseDescription;
        chaseDescription.position = {-4.0F, -2.0F};
        chaseDescription.speed = 2.0F;
        chaseDescription.behavior = AgentBehavior::Chase;
        const auto chaseHandle = ai.createAgent(chaseDescription);
        chaser.addComponent<AiAgent>(chaseHandle);
        chaser.addComponent<FollowTarget>(player);

        engine::GameObject& fleer =
            addSprite(scene, "Flee Agent", texture, {4.0F, -2.0F}, {86.0F, 86.0F}, {110, 235, 140, 255});
        AgentDesc fleeDescription;
        fleeDescription.position = {4.0F, -2.0F};
        fleeDescription.speed = 1.5F;
        fleeDescription.behavior = AgentBehavior::Flee;
        const auto fleeHandle = ai.createAgent(fleeDescription);
        fleer.addComponent<AiAgent>(fleeHandle);
        fleer.addComponent<FollowTarget>(player);

        engine::GameObject& patroller =
            addSprite(scene, "Patrol Agent", texture, {-4.0F, 1.0F}, {86.0F, 86.0F}, {255, 210, 80, 255});
        AgentDesc patrolDescription;
        patrolDescription.position = {-4.0F, 1.0F};
        patrolDescription.behavior = AgentBehavior::Patrol;
        patrolDescription.patrolPoints = {{-4.0F, 2.0F}, {-3.0F, 2.0F}, {-3.0F, 1.0F}, {-4.0F, 1.0F}};
        const auto patrolHandle = ai.createAgent(patrolDescription);
        patroller.addComponent<AiAgent>(patrolHandle);

        return scene;
    }
} // namespace

auto main() -> int
{
    try
    {
        engine::EngineConfig config;
        config.appName = "Dungeon Crawler";
        config.windowSize = windowSize;
        config.debugBackend = engine::DebugBackend::ImGui; // FPS-counter rechtsboven, aan/uit met F3

        engine::Engine game{config};
        std::cout << "Press F3 to show or hide the FPS counter.\n";
        std::cout << "AI demo: blue target, orange chaser, green fleer, yellow patroller, red blocked area.\n";

        // Demo persistence: award 100 gold every launch.
        auto save = engine::PersistenceFacade::loadGame(SAVE_SLOT).value_or(engine::DataNode::makeObject());

        const auto gold = save.get("gold") ? save.get("gold")->tryInt().value_or(0) : 0;

        save.set("gold", engine::DataNode(gold + 100));
        engine::PersistenceFacade::saveGame(SAVE_SLOT, save);

        std::cout << "Player has " << gold + 100 << " gold.\n";

        const engine::TextureHandle texture = engine::AssetsFacade::createTexture(makeDemoTexture());
        engine::Scene& scene = createDemoScene(game, texture);

        engine::GameObject& inputPlayer = scene.createGameObject("Input Player");
        inputPlayer.addComponent<PlayerController>();

        // Demo Input
        const auto listener = std::make_unique<PlayerController>(inputPlayer);
        const auto counter = std::make_unique<Counter>();
        engine::InputFacade::addKeyListener(listener.get());
        engine::InputFacade::addMouseListener(counter.get());

        // - Action binding
        engine::InputFacade::bindAction("Jump", engine::KeyCode::Space);
        engine::InputFacade::bindAction("Jump", engine::KeyCode::W);
        engine::InputFacade::bindAction("Jump", engine::MouseButton::Left);

        game.run();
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
