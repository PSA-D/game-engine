#include "facades/AudioFacade.h"

#include "core/facades/AudioBinding.h"
#include "runtime/AudioCategory.h"
#include "subsystems/audio/AudioSubsystem.h"

#include <stdexcept>

namespace
{
    engine::AudioCategory toSubsystemCategory(engine::AudioCategory category)
    {
        switch (category)
        {
        case engine::AudioCategory::Master:
            return engine::AudioCategory::Master;
        case engine::AudioCategory::Music:
            return engine::AudioCategory::Music;
        case engine::AudioCategory::Sfx:
            return engine::AudioCategory::Sfx;
        }

        throw std::logic_error("Onbekende AudioCategory");
    }
} // namespace

namespace engine
{
    void AudioFacade::setVolume(AudioCategory category, float volume)
    {
        getAudioSubsystem().setCategoryVolume(toSubsystemCategory(category), volume);
    }

    float AudioFacade::getVolume(AudioCategory category)
    {
        return getAudioSubsystem().getCategoryVolume(toSubsystemCategory(category));
    }

    void AudioFacade::setMuted(AudioCategory category, bool muted)
    {
        getAudioSubsystem().setCategoryMuted(toSubsystemCategory(category), muted);
    }

    bool AudioFacade::isMuted(AudioCategory category)
    {
        return getAudioSubsystem().isCategoryMuted(toSubsystemCategory(category));
    }

    void AudioFacade::stopAll()
    {
        getAudioSubsystem().stopAll();
    }
} // namespace engine
