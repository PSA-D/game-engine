#pragma once

namespace engine
{
    // De vier fasen van één frame. De GameLoop roept ze elk frame in deze vaste volgorde aan:
    //   input() → [stop bij isQuitRequested()] → gameplay() → render() → present()
    // De engine gebruikt EngineLoopPhases (de echte subsystemen); tests geven een spy mee.
    class IGameLoopPhases
    {
    public:
        IGameLoopPhases() = default;
        virtual ~IGameLoopPhases() = default;

        IGameLoopPhases(const IGameLoopPhases&) = delete;
        auto operator=(const IGameLoopPhases&) -> IGameLoopPhases& = delete;
        IGameLoopPhases(IGameLoopPhases&&) = delete;
        auto operator=(IGameLoopPhases&&) -> IGameLoopPhases& = delete;

        // Verwerkt de input van dit frame
        virtual void input() = 0;

        // Heeft de input om stoppen gevraagd? Dan stopt de loop vóór gameplay.
        [[nodiscard]] virtual bool isQuitRequested() const = 0;

        // Werkt de wereld bij: physics, scripts, AI, animatie, audio, editor, UI, debug en opruimen.
        // De deltaTime komt uit Time (per kanaal).
        virtual void gameplay() = 0;

        // Tekent het frame (scene, debug, UI) in de backbuffer.
        virtual void render() = 0;

        // Zet het getekende frame op het scherm.
        virtual void present() = 0;

        // Toggled de Level Editor
        virtual void toggleEditing() = 0;
    };
} // namespace engine
