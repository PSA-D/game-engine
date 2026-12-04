#include "facades/AudioFacade.h"

#include "core/facades/AudioFacadeBinding.h"
#include "platform/VoiceHandle.h"
#include "subsystems/audio/AudioCategory.h"
#include "subsystems/audio/AudioSubsystem.h"

#include <stdexcept>

namespace
{
    engine::subsystems::AudioSubsystem* boundAudio = nullptr;

    engine::subsystems::AudioSubsystem& audio()
    {
        if (boundAudio == nullptr)
            throw std::logic_error("AudioFacade gebruikt terwijl er geen engine is");

        return *boundAudio;
    }

    engine::subsystems::AudioCategory toSubsystemCategory(engine::AudioCategory category)
    {
        switch (category)
        {
        case engine::AudioCategory::Master:
            return engine::subsystems::AudioCategory::Master;
        case engine::AudioCategory::Music:
            return engine::subsystems::AudioCategory::Music;
        case engine::AudioCategory::Sfx:
            return engine::subsystems::AudioCategory::Sfx;
        }
        throw std::logic_error("Onbekende AudioCategory");
    }

    engine::platform::VoiceHandle toPlatformVoice(engine::VoiceHandle voice) noexcept
    {
        return engine::platform::VoiceHandle{voice.id};
    }

    engine::VoiceHandle toFacadeVoice(engine::platform::VoiceHandle voice) noexcept
    {
        return engine::VoiceHandle{voice.id};
    }
} // namespace

namespace engine
{
    void bindAudioFacade(subsystems::AudioSubsystem& audioSubsystem) noexcept
    {
        boundAudio = &audioSubsystem;
    }

    void unbindAudioFacade() noexcept
    {
        boundAudio = nullptr;
    }

    VoiceHandle AudioFacade::playMusic(AudioClipHandle clip, bool loop, float fadeIn)
    {
        return toFacadeVoice(audio().playMusic(clip, loop, fadeIn));
    }

    void AudioFacade::stopMusic(VoiceHandle voice, float fadeOut)
    {
        audio().stopMusic(toPlatformVoice(voice), fadeOut);
    }

    void AudioFacade::pauseMusic(VoiceHandle voice)
    {
        audio().pauseMusic(toPlatformVoice(voice));
    }

    void AudioFacade::resumeMusic(VoiceHandle voice)
    {
        audio().resumeMusic(toPlatformVoice(voice));
    }

    void AudioFacade::setMusicVolume(VoiceHandle voice, float volume, float fadeDuration)
    {
        audio().setMusicVolume(toPlatformVoice(voice), volume, fadeDuration);
    }

    VoiceHandle AudioFacade::crossfadeMusic(AudioClipHandle clip, float duration)
    {
        return toFacadeVoice(audio().crossfadeMusic(clip, duration));
    }

    VoiceHandle AudioFacade::playSfx(AudioClipHandle clip, float volume, float pitch)
    {
        return toFacadeVoice(audio().playSfx(clip, volume, pitch));
    }

    void AudioFacade::stopSfx(VoiceHandle voice)
    {
        audio().stopSfx(toPlatformVoice(voice));
    }

    void AudioFacade::stopAll()
    {
        audio().stopAll();
    }

    void AudioFacade::setVolume(AudioCategory category, float volume)
    {
        audio().setCategoryVolume(toSubsystemCategory(category), volume);
    }

    float AudioFacade::getVolume(AudioCategory category)
    {
        return audio().getCategoryVolume(toSubsystemCategory(category));
    }

    void AudioFacade::setMuted(AudioCategory category, bool muted)
    {
        audio().setCategoryMuted(toSubsystemCategory(category), muted);
    }

    bool AudioFacade::isMuted(AudioCategory category)
    {
        return audio().isCategoryMuted(toSubsystemCategory(category));
    }

    void AudioFacade::setLevelSoundtrack(const std::string& levelName, AudioClipHandle clip,
                                         float crossfadeDuration)
    {
        audio().setLevelSoundtrack(levelName, clip, crossfadeDuration);
    }

    void AudioFacade::clearLevelSoundtrack(const std::string& levelName)
    {
        audio().clearLevelSoundtrack(levelName);
    }

    bool AudioFacade::hasLevelSoundtrack(const std::string& levelName)
    {
        return audio().hasLevelSoundtrack(levelName);
    }
} // namespace engine