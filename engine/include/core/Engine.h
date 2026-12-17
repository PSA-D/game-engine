#pragma once

#include "EngineConfig.h"

#include <memory>

namespace engine
{
    class EngineImpl;
    class SceneManager;
} // namespace engine

namespace engine::subsystems
{
    class AISubsystem;
} // namespace engine::subsystems

namespace engine
{
    // De enige ingang voor de game.
    // - De constructor zet via de composition root (EngineImpl) alle onderdelen op.
    // - run() draait de game tot hij stopt.
    // - De destructor ruimt alles op in omgekeerde volgorde.
    // Backends blijven verborgen achter EngineImpl; gameplaycode krijgt toegang tot scènes en AI.
    class Engine
    {
    public:
        explicit Engine(const EngineConfig& config);
        ~Engine();

        Engine(const Engine&) = delete;
        auto operator=(const Engine&) -> Engine& = delete;
        Engine(Engine&&) = delete;
        auto operator=(Engine&&) -> Engine& = delete;

        void run();
        [[nodiscard]] SceneManager& getSceneManager();
        [[nodiscard]] subsystems::AISubsystem& getAISubsystem() noexcept;

    private:
        std::unique_ptr<EngineImpl> impl;
    };
} // namespace engine
