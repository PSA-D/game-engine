#pragma once

namespace engine
{
    class Scene;
    class SceneManager;
} // namespace engine

namespace game
{
    // Maakt de physics-demo als eigen scene (nog niet actief): een afgesloten speelveld met muren, een stuiterbal,
    // een helling, een stapel kisten, een doelzone (trigger) en een laser die met Physics::raycast kijkt.
    //
    // Wat je ziet:
    // - alles wat botst, licht kort wit op (ook de muren);
    // - de bal draait mee als hij rolt of ergens langs schampt (de streep op de bal);
    // - de doelzone licht op zolang de bal erin is;
    // - de laser stopt op het eerste object dat hij raakt; het rode puntje is het raakpunt (geel bij een trigger).
    // Daarnaast staat alles ook in de console: [Botsing], [Stuit], [Trigger] en [Laser].
    //
    // Toetsen: B = trap tegen de bal, L = laser uitlezen in de console.
    //
    // Eenheden: 1 unit = 1 meter, y-as naar beneden. Het speelveld is 20 breed en 12 hoog.
    // Vereist een draaiende engine (de textures worden via AssetsFacade gemaakt).
    engine::Scene& createPhysicsDemoScene(engine::SceneManager& sceneManager);
} // namespace game
