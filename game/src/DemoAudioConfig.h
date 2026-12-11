#pragma once

#include "facades/AssetsFacade.h"
#include "runtime/AssetHandles.h"
#include "runtime/AudioSource.h"
#include "utils/Size.h"

#include <algorithm>
#include <cstddef>

namespace demo
{
    inline constexpr engine::Size WINDOW_SIZE{1280, 720};
    inline constexpr const char* SAVE_SLOT = "demo";
    inline constexpr float VOLUME_STEP = 0.1F;
    inline constexpr float DEFAULT_MUSIC_VOLUME = 0.8F;
    inline constexpr float DEFAULT_SFX_VOLUME = 1.0F;
    inline constexpr float DEFAULT_FADE_DURATION_SEC = 1.5F;

    inline constexpr const char* LEVEL1_MUSIC_ASSET = "audio/sample1.ogg";
    inline constexpr const char* LEVEL2_MUSIC_ASSET = "audio/sample2.ogg";
    inline constexpr const char* EXTRA_MUSIC_ASSET = "audio/sample3.ogg";
    inline constexpr const char* CONTEXT_EXPLORATION_MUSIC_ASSET = "audio/exploration.ogg";
    inline constexpr const char* CONTEXT_COMBAT_MUSIC_ASSET = "audio/combat.ogg";
    inline constexpr const char* CONTEXT_SAFEZONE_MUSIC_ASSET = "audio/safezone.ogg";
    inline constexpr const char* LAYER_BASE_ASSET = "audio/sample1.ogg";
    inline constexpr const char* LAYER_PERC_ASSET = "audio/sample2.ogg";
    inline constexpr const char* LAYER_SYNTH_ASSET = "audio/sample3.ogg";
    inline constexpr const char* SFX_SLASH_ASSET = "audio/slashsfx.ogg";
    inline constexpr const char* SFX_COIN_ASSET = "audio/coinsfx.ogg";

    enum class GameContext
    {
        Exploration,
        Combat,
        SafeZone,
    };

    struct MusicLayerState
    {
        engine::AudioSource& source;
        const char* name;
        bool enabled{false};
        float targetVolume{0.8F};
        float currentVolume{0.0F};
    };

    struct FadeJob
    {
        engine::AudioSource* source{nullptr};
        float startVolume{0.0F};
        float endVolume{0.0F};
        float elapsed{0.0F};
        float duration{0.0F};
        bool stopWhenFinished{false};
        bool active{false};
    };

    [[nodiscard]] inline auto clampVolume(float value) noexcept -> float
    {
        return std::clamp(value, 0.0F, 1.0F);
    }

    [[nodiscard]] inline auto contextToString(GameContext context) noexcept -> const char*
    {
        switch (context)
        {
        case GameContext::Exploration:
            return "Exploration";
        case GameContext::Combat:
            return "Combat";
        case GameContext::SafeZone:
            return "SafeZone";
        }
        return "Exploration";
    }

    [[nodiscard]] inline auto resolveClipHandle(const char* assetPath) -> engine::AudioClipHandle
    {
        return engine::AssetsFacade::loadAudioClip(assetPath);
    }
} // namespace demo