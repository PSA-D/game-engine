#pragma once

#include "GameObject.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace engine
{
    class GameObject;
    class Level;
    class Region;

    // Functie voor hoe een level gemaakt moet worden.
    // Hierdoor kan het level precies hetzelfde opgebouwd worden.
    //
    // Voorbeeld:
    // void buildLevel1(Level& level) {
    //     Region& main = level.createRegion("Main");
    //     GameObject& player = main.createGameObject("Player");
    //     player.addComponent<Sprite>("player.png");
    //
    //     for (int i = 0; i < 5; ++i)
    //     {
    //         GameObject& enemy = main.createGameObject("Enemy");
    //         enemy.addComponent<Sprite>("enemy.png");
    //     }
    //     level.activateRegion(main);
    // }
    using LevelBuilder = std::function<void(Level& level)>;

    // Een scene: een verzameling Levels, waarvan er één actief is.
    // De actieve Region van het actieve Level is het deel van de wereld waar het spel zich nu afspeelt.
    //
    // Wat "de actieve inhoud" betekent: createGameObject() en alle find-functies werken op de actieve Region van het
    // actieve Level. Objecten in andere Regions of Levels worden niet gevonden, ook al bestaan ze nog.
    //
    // - Een nieuw Level is niet vanzelf actief. Activeer het met activateLevel().
    // - Een Scene bezit zijn Levels. Hij kan niet gekopieerd of verplaatst worden.
    class Scene
    {
    public:
        Scene(std::uint64_t sceneId, std::string sceneName);
        ~Scene();
        Scene(const Scene&) = delete;
        auto operator=(const Scene&) -> Scene& = delete;
        Scene(Scene&&) = delete;
        auto operator=(Scene&&) -> Scene& = delete;

        [[nodiscard]] std::uint64_t getId() const;
        [[nodiscard]] const std::string& getName() const;

        void updateBehaviours() const;

        // ---- Levels ----

        Level& createLevel(std::string_view levelName);

        // Geeft false (en verandert niets) als het Level niet bij deze Scene hoort.
        bool activateLevel(Level& level);

        // nullptr als er geen actief Level is.
        [[nodiscard]] Level* getActiveLevel();
        [[nodiscard]] const Level* getActiveLevel() const;

        // In volgorde van aanmaken.
        [[nodiscard]] std::vector<Level*> getLevels();
        [[nodiscard]] std::vector<const Level*> getLevels() const;

        // Vervangt het actieve Level door het gegeven Level, dat meteen actief wordt.
        // Het oude Level wordt vernietigd, met al zijn objecten.
        // Was er geen actief Level, dan wordt het nieuwe gewoon toegevoegd.
        // Gooit std::invalid_argument bij nullptr.
        // Niet aanroepen tijdens een Update: verwijzingen naar het oude Level zijn daarna ongeldig.
        void replaceLevel(std::unique_ptr<Level> level);

        // Geeft aan hoe een level gemaakt moet worden en slaat dat op,
        // zodat het level op dezelfde manier opgestart kan worden
        Level& loadLevel(const std::string& levelName, LevelBuilder builder);
        void requestLevelRestart() noexcept;
        void destroyLevel(const Level& level);
        // Start het level opnieuw als er een restart is aangevraagd.
        // Roep dit aan op het einde van een frame in de GameLoop.
        void applyRequestedLevelRestart();

        // ---- GameObjects (in de actieve Region van het actieve Level) ----

        // Gooit std::logic_error als er geen actief Level met een actieve Region is.
        GameObject& createGameObject(std::string_view objectName) const;

        // nullptr als er niets gevonden wordt.
        [[nodiscard]] GameObject* findGameObject(std::uint64_t id) const;
        // Het eerste object (in volgorde van aanmaken) met deze naam.
        [[nodiscard]] GameObject* find(std::string_view objectName) const;
        [[nodiscard]] std::vector<GameObject*> findWithTag(std::string_view tag) const;

        // Alle componenten van type T op de objecten in de actieve Region.
        template <class T>
        [[nodiscard]] std::vector<T*> findComponents()
        {
            std::vector<T*> result;
            for (auto* gameObject : collectActiveGameObjects())
            {
                const auto components = gameObject->getComponents<T>();
                result.insert(result.end(), components.begin(), components.end());
            }
            return result;
        }

        // Ruimt de aangevraagde vernietigingen op, in alle Regions van alle Levels.
        // Aan te roepen aan het eind van een frame.
        void processPendingDestruction() const;

        [[nodiscard]] std::vector<GameObject*> collectActiveGameObjects() const;

    private:
        [[nodiscard]] Region* getActiveRegion() const;
        void buildAndActivate(const std::string& levelName);

        std::uint64_t id;
        std::string name;
        std::vector<std::unique_ptr<Level>> levels;
        Level* activeLevel{nullptr};

        // Verzameling van level builder methodes
        std::unordered_map<std::string, LevelBuilder> builders;
        bool restartLevelRequested = false;
    };
} // namespace engine
