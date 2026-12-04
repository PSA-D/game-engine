#include "../../engine/src/core/GameLoop.h"
#include "core/Engine.h"
#include "core/EngineConfig.h"
#include "facades/InputFacade.h"
#include "facades/PersistenceFacade.h"
#include "runtime/GameObject.h"
#include "runtime/Level.h"
#include "runtime/Region.h"
#include "runtime/SceneManager.h"

#include <cstdlib>
#include <exception>
#include <iostream>

namespace
{
    constexpr engine::Size windowSize{1280, 720};
    constexpr const char* SAVE_SLOT = "demo";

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
        }
        void onKeyUp(engine::KeyCode key) override
        {
            if (key == engine::KeyCode::Space)
                std::cout << "Jump ended" << "\n";
        }
    };
} // namespace

auto main() -> int
{
    try
    {
        engine::EngineConfig config;
        config.appName = "Dungeon Crawler";
        config.windowSize = windowSize;

        engine::Engine game{config};

        // Demo persistence: award 100 gold every launch.
        auto save = engine::PersistenceFacade::loadGame(SAVE_SLOT).value_or(engine::DataNode::makeObject());

        const auto gold = save.get("gold") ? save.get("gold")->tryInt().value_or(0) : 0;

        save.set("gold", engine::DataNode(gold + 100));
        engine::PersistenceFacade::saveGame(SAVE_SLOT, save);

        std::cout << "Player has " << gold + 100 << " gold.\n";

        // Demo GameObject & Scene & Level & Region
        engine::Scene& scene = game.getSceneManager().createScene("MainScene");
        engine::Level& level = scene.createLevel("Level1");
        engine::Region& region = level.createRegion("Main");

        level.activateRegion(region);
        scene.activateLevel(level);

        engine::GameObject& player = region.createGameObject("Player");
        player.addComponent<PlayerController>();

        game.getSceneManager().activateScene(scene);

        // Demo Input
        auto* listener = player.getComponent<PlayerController>();
        engine::InputFacade::addKeyListener(listener);

        // - Action binding
        engine::InputFacade::bindAction("Jump", engine::KeyCode::Space);
        engine::InputFacade::bindAction("Jump", engine::KeyCode::W);
        engine::InputFacade::bindAction("Jump", engine::MouseButton::Left);

        game.run();
    }
    catch (const std::exception& e)
    {
        std::cerr << "Fatal: " << e.what() << '\n';
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
