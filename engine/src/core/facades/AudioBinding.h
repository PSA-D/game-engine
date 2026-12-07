#pragma once

namespace engine::subsystems
{
    class AudioSubsystem;
}

namespace engine
{
    void bindAudio(subsystems::AudioSubsystem& audio) noexcept;
    void unbindAudio() noexcept;
    subsystems::AudioSubsystem& getAudioSubsystem();
} // namespace engine
