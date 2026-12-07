#include "core/facades/AudioBinding.h"

#include "subsystems/audio/AudioSubsystem.h"

#include <stdexcept>

namespace
{
    engine::subsystems::AudioSubsystem* audioSubsystem = nullptr;
}

namespace engine
{
    void bindAudio(subsystems::AudioSubsystem& audio) noexcept
    {
        audioSubsystem = &audio;
    }

    void unbindAudio() noexcept
    {
        audioSubsystem = nullptr;
    }

    subsystems::AudioSubsystem& getAudioSubsystem()
    {
        if (audioSubsystem == nullptr)
        {
            throw std::logic_error("Audio gebruikt terwijl er geen engine draait");
        }

        return *audioSubsystem;
    }
} // namespace engine
