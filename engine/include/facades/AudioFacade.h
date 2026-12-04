#pragma once

#include "assets/AudioClipHandle.h"

#include <cstdint>
#include <string>

namespace engine
{
    enum class AudioCategory : std::uint8_t
    {
        Master,
        Music,
        Sfx
    };

    struct VoiceHandle
    {
        std::uint64_t id{0};

        [[nodiscard]] constexpr bool isValid() const noexcept { return id != 0; }
        friend constexpr bool operator==(const VoiceHandle&, const VoiceHandle&) = default;
    };

    class AudioFacade
    {
    public:
        AudioFacade() = delete;

        // ---- Muziek ----
        static VoiceHandle playMusic(AudioClipHandle clip, bool loop = true, float fadeIn = 0.0F);
        static void stopMusic(VoiceHandle voice, float fadeOut = 0.0F);
        static void pauseMusic(VoiceHandle voice);
        static void resumeMusic(VoiceHandle voice);
        static void setMusicVolume(VoiceHandle voice, float volume, float fadeDuration = 0.0F);
        static VoiceHandle crossfadeMusic(AudioClipHandle clip, float duration = 1.0F);

        // ---- Effecten ----
        static VoiceHandle playSfx(AudioClipHandle clip, float volume = 1.0F, float pitch = 1.0F);
        static void stopSfx(VoiceHandle voice);
        static void stopAll();

        // ---- Volume en mute ----
        static void setVolume(AudioCategory category, float volume);
        [[nodiscard]] static float getVolume(AudioCategory category);
        static void setMuted(AudioCategory category, bool muted);
        [[nodiscard]] static bool isMuted(AudioCategory category);

        // ---- Soundtrack per level ----
        static void setLevelSoundtrack(const std::string& levelName, AudioClipHandle clip,
                                       float crossfadeDuration = 1.0F);
        static void clearLevelSoundtrack(const std::string& levelName);
        [[nodiscard]] static bool hasLevelSoundtrack(const std::string& levelName);
    };
} // namespace engine