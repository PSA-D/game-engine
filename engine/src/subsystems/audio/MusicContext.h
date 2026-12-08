#pragma once

#include <string>
#include <unordered_map>

namespace engine::subsystems
{
    enum class MusicContext
    {
        Exploration,
        Tension,
        Combat,
        Safe
    };

    struct MusicLayerTarget
    {
        float volume{1.0F};
        bool stopIfZero{false};
    };

    struct MusicContextProfile
    {
        float transitionDuration{1.0F};
        std::unordered_map<std::string, MusicLayerTarget> layerTargets;
    };

    struct MusicContextChanged
    {
        MusicContext context{MusicContext::Exploration};
        float transitionDuration{-1.0F}; // < 0 gebruikt het profiel-standaard
    };
} // namespace engine::subsystems
