#include "subsystems/audio/MusicContextConfig.h"

#include "subsystems/audio/AudioSubsystem.h"
#include "subsystems/audio/MusicContext.h"

namespace engine::subsystems
{
    void configureDefaultMusicContexts(AudioSubsystem& audioSubsystem)
    {
        MusicContextProfile exploration;
        exploration.transitionDuration = 1.2F;
        exploration.layerTargets["ambient"] = MusicLayerTarget{.volume = 1.0F, .stopIfZero = false};
        exploration.layerTargets["tension"] = MusicLayerTarget{.volume = 0.0F, .stopIfZero = false};
        exploration.layerTargets["combat"] = MusicLayerTarget{.volume = 0.0F, .stopIfZero = false};

        MusicContextProfile tension;
        tension.transitionDuration = 0.8F;
        tension.layerTargets["ambient"] = MusicLayerTarget{.volume = 0.7F, .stopIfZero = false};
        tension.layerTargets["tension"] = MusicLayerTarget{.volume = 0.85F, .stopIfZero = false};
        tension.layerTargets["combat"] = MusicLayerTarget{.volume = 0.0F, .stopIfZero = false};

        MusicContextProfile combat;
        combat.transitionDuration = 0.5F;
        combat.layerTargets["ambient"] = MusicLayerTarget{.volume = 0.25F, .stopIfZero = false};
        combat.layerTargets["tension"] = MusicLayerTarget{.volume = 0.5F, .stopIfZero = false};
        combat.layerTargets["combat"] = MusicLayerTarget{.volume = 1.0F, .stopIfZero = false};

        MusicContextProfile safe;
        safe.transitionDuration = 1.5F;
        safe.layerTargets["ambient"] = MusicLayerTarget{.volume = 0.8F, .stopIfZero = false};
        safe.layerTargets["tension"] = MusicLayerTarget{.volume = 0.0F, .stopIfZero = true};
        safe.layerTargets["combat"] = MusicLayerTarget{.volume = 0.0F, .stopIfZero = true};

        audioSubsystem.configureMusicContext(MusicContext::Exploration, exploration);
        audioSubsystem.configureMusicContext(MusicContext::Tension, tension);
        audioSubsystem.configureMusicContext(MusicContext::Combat, combat);
        audioSubsystem.configureMusicContext(MusicContext::Safe, safe);
    }
} // namespace engine::subsystems
