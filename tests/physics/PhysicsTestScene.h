#pragma once

#include "runtime/GameObject.h"
#include "runtime/Level.h"
#include "runtime/Region.h"
#include "runtime/Scene.h"
#include "utils/Vector2.h"

#include <string_view>

namespace engine::subsystems::test
{
    // Test-hulp: een Scene met één actief Level en één actieve Region,
    // zodat Scene::findComponents (en dus PhysicsSubsystem) de objecten ziet.
    struct PhysicsTestScene
    {
        Scene scene{1, "Physics"};
        Level* level{nullptr};
        Region* region{nullptr};

        PhysicsTestScene()
        {
            level = &scene.createLevel("Level");
            region = &level->createRegion("Main");
            level->activateRegion(*region);
            scene.activateLevel(*level);
        }

        // Maakt een GameObject in de actieve Region, op de gegeven (lokale) positie.
        GameObject& spawn(std::string_view name, Vector2 position = {}) const
        {
            GameObject& gameObject = scene.createGameObject(name);
            gameObject.getTransform().setLocalPosition(position);
            return gameObject;
        }
    };
} // namespace engine::subsystems::test
